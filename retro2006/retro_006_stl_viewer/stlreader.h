//------------------------------------------------------------------------------

#ifndef STLREADER_H
#define STLREADER_H

#define OGL_PI 3.1416f

//------------------------------------------------------------------------------
typedef unsigned char byte;
//------------------------------------------------------------------------------

struct STLFACET
{
   float Normal[3];
   float Ver1[3];
   float Ver2[3];
   float Ver3[3];
};

class STLREADER
{
   public:
      STLREADER();
      ~STLREADER();
      bool ReadSTLFile(const char *);
      void DrawObject();

   private:
      STLFACET *facet;
      int facetnum;
};

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
