//------------------------------------------------------------------------------

#ifndef NODE_H
#define NODE_H

//------------------------------------------------------------------------------

template <class NodeElement>
class NODE
{
   public:
      NODE();
      void SetNodeElement(NodeElement);
      NodeElement GetNodeElement();
      NODE<NodeElement>
         *_Prev,
         *_Next;

   private:
      NodeElement _ne;
};

//------------------------------------------------------------------------------
//Public:

template <class NodeElement>
NODE<NodeElement>::NODE()
{
   _Prev=0;
   _Next=0;
}

template <class NodeElement>
void NODE<NodeElement>::SetNodeElement(NodeElement ne)
{
   _ne=ne;
}

template <class NodeElement>
NodeElement NODE<NodeElement>::GetNodeElement()
{
   return _ne;
}

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
