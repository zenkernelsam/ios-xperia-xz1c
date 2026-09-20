// -[GCDLinkedListEnumerator initWithLinkedList:] @ 0x10022dd80
GCDLinkedListEnumerator *__cdecl -[GCDLinkedListEnumerator initWithLinkedList:](
        GCDLinkedListEnumerator *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  GCDLinkedListEnumerator *v5; // x0
  GCDLinkedListEnumerator *v6; // x20
  GCDLinkedListNode *v7; // x0
  GCDLinkedListNode *currentNode; // x8
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___GCDLinkedListEnumerator;
  v5 = -[GCDLinkedListEnumerator init](&v10, "init");
  v6 = v5;
  if ( v5 )
  {
    objc_storeWeak((id *)&v5->_linkedList, v4);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "head"));
    currentNode = v6->_currentNode;
    v6->_currentNode = v7;
    objc_release(currentNode);
  }
  objc_release(v4);
  return v6;
}
