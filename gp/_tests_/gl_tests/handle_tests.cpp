#include <gp/gl/handle.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <utility>
#include <vector>

namespace {
std::vector<GLuint> deleted{};

struct RecordingDeleter {
  void operator()(const GLuint id) const noexcept { deleted.push_back(id); }
};

using TestHandle = gp::gl::Handle<RecordingDeleter>;

class HandleTest : public ::testing::Test {
protected:
  void SetUp() override { deleted.clear(); }
};

TEST_F(HandleTest, Destructor_DeletesTheObject) {
  { const TestHandle handle{7u}; }
  EXPECT_EQ(deleted, std::vector<GLuint>{7u});
}

TEST_F(HandleTest, Empty_DeletesNothing) {
  { const TestHandle handle{}; }
  EXPECT_TRUE(deleted.empty());
}

TEST_F(HandleTest, MoveConstruct_TransfersOwnership) {
  {
    TestHandle source{3u};
    const TestHandle target{std::move(source)};
    EXPECT_EQ(source.get(), 0u);
    EXPECT_EQ(target.get(), 3u);
    EXPECT_FALSE(source);
    EXPECT_TRUE(target);
  }
  EXPECT_EQ(deleted, std::vector<GLuint>{3u});
}

TEST_F(HandleTest, MoveAssign_DeletesThePreviousObject) {
  TestHandle source{1u};
  TestHandle target{2u};
  target = std::move(source);
  EXPECT_EQ(deleted, std::vector<GLuint>{2u});
  EXPECT_EQ(target.get(), 1u);
  EXPECT_EQ(source.get(), 0u);
}

TEST_F(HandleTest, SelfMoveAssign_KeepsTheObject) {
  TestHandle handle{5u};
  auto &same = handle;
  handle = std::move(same);
  EXPECT_TRUE(deleted.empty());
  EXPECT_EQ(handle.get(), 5u);
}

TEST_F(HandleTest, Release_GivesUpOwnership) {
  GLuint released{};
  {
    TestHandle handle{9u};
    released = handle.release();
  }
  EXPECT_EQ(released, 9u);
  EXPECT_TRUE(deleted.empty());
}

TEST_F(HandleTest, Reset_DeletesAndTakesTheNewObject) {
  TestHandle handle{4u};
  handle.reset(8u);
  EXPECT_EQ(deleted, std::vector<GLuint>{4u});
  EXPECT_EQ(handle.get(), 8u);
}

TEST(CheckCreated, Zero_Throws) { EXPECT_THROW(gp::gl::check_created(0u, "texture"), std::runtime_error); }

TEST(CheckCreated, NonZero_ReturnsTheName) { EXPECT_EQ(gp::gl::check_created(11u, "texture"), 11u); }
} // namespace
