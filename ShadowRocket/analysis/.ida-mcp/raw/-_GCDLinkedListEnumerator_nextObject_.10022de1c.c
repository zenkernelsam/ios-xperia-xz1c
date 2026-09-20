// -[GCDLinkedListEnumerator nextObject] @ 0x10022de1c
id __cdecl -[GCDLinkedListEnumerator nextObject](GCDLinkedListEnumerator *self, SEL a2)
{
  GCDLinkedListNode *currentNode; // x0
  id v4; // x20
  GCDLinkedListNode *v5; // x0
  GCDLinkedListNode *v6; // x8

  currentNode = self->_currentNode;
  if ( currentNode )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](currentNode, "value"));
    v5 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](self->_currentNode, "next"));
    v6 = self->_currentNode;
    self->_currentNode = v5;
    objc_release(v6);
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}
