//------------------------------------------------------------------------------

#ifndef LIST_H
#define LIST_H

#include "node.h"

//------------------------------------------------------------------------------

template <class ListType>
class LIST
{
   public:
      LIST();
      ~LIST();
      bool Rewind();
      bool Next();
      bool Prev();
      void AddNode(ListType);
      bool DelThisNode(ListType);
      bool DelNode();
      bool DelList();
      bool GetNode(ListType *);
      bool SetNode(ListType);
      unsigned int GetCount();

   private:
      unsigned int
         _Count;
      NODE<ListType>
         *_Begin,
         *_End,
         *_Curr;
};

//------------------------------------------------------------------------------
//Public:

template <class ListType>
LIST<ListType>::LIST()
{
   _Begin=0;
   _End=0;
   _Curr=0;
   _Count=0;
}

template <class ListType>
LIST<ListType>::~LIST()
{
   DelList();
}

template <class ListType>
bool LIST<ListType>::Rewind()
{
   if(_Count)
   {
      _Curr=_Begin;
      return true;
   }
   return false;
}

template <class ListType>
bool LIST<ListType>::Next()
{
   if(_Count&&_Curr->_Next!=0)
   {
      _Curr=_Curr->_Next;
      return true;
   }
   return false;
}

template <class ListType>
bool LIST<ListType>::Prev()
{
   if(_Count&&_Curr->_Prev!=0)
   {
      _Curr=_Curr->_Prev;
      return true;
   }
   return false;
}

template <class ListType>
void LIST<ListType>::AddNode(ListType ne)
{
   NODE<ListType> *temp=new NODE<ListType>;
   temp->SetNodeElement(ne);
   if(_Count)
   {
      _End->_Next=temp;
      _End->_Next->_Prev=_End;
      _End=_End->_Next;
   }
   else
   {
      _Begin=temp;
      _Curr=temp;
      _End=temp;
   }
   _Count++;
}

template <class ListType>
bool LIST<ListType>::DelThisNode(ListType ne)
{
   if(Rewind())
   {
      do
      {
         if(_Curr->GetNodeElement()==ne)
         {
            if(_Curr!=_Begin)
               _Curr->_Prev->_Next=_Curr->_Next;
            if(_Curr!=_End)
               _Curr->_Next->_Prev=_Curr->_Prev;
            if(_Curr==_Begin)
               _Begin=_Curr->_Next;
            if(_Curr==_End)
               _End=_Curr->_Prev;
            delete _Curr;
            Rewind();
            _Count--;
            return true;
         }
      }while(Next());
   }
   return false;
}

template <class ListType>
bool LIST<ListType>::DelNode()
{
   if(_Count)
   {
      NODE<ListType> *temp;
      if(_Curr!=_Begin)
         _Curr->_Prev->_Next=_Curr->_Next;
      if(_Curr!=_End)
         _Curr->_Next->_Prev=_Curr->_Prev;
      if(_Curr==_Begin)
         _Begin=_Curr->_Next;
      if(_Curr==_End)
         _End=_Curr->_Prev;
      delete _Curr;
      Rewind();
      _Count--;
      return true;
   }
   return false;
}

template <class ListType>
bool LIST<ListType>::DelList()
{
   if(Rewind())
   {
      do
      {
         DelNode();
         Next();
      }while(_Count);
      return true;
   }
   return false;
}

template <class ListType>
bool LIST<ListType>::GetNode(ListType *ne)
{
   if(_Count)
   {
      *ne=_Curr->GetNodeElement();
      return true;
   }
   else
      return false;
}

template <class ListType>
bool LIST<ListType>::SetNode(ListType ne)
{
   _Curr->SetNodeElement(ne);
}

template <class ListType>
unsigned int LIST<ListType>::GetCount()
{
   return _Count;
}

//------------------------------------------------------------------------------

#endif

//------------------------------------------------------------------------------
