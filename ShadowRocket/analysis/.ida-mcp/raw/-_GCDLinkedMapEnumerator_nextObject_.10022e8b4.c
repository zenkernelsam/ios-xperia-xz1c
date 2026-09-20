// -[GCDLinkedMapEnumerator nextObject] @ 0x10022e8b4
id __cdecl -[GCDLinkedMapEnumerator nextObject](GCDLinkedMapEnumerator *self, SEL a2)
{
  _GCDLinkedMapNode *currentNode; // x8
  __int64 v4; // x9
  id v5; // x20

  currentNode = self->_currentNode;
  if ( currentNode )
  {
    v4 = 32;
    if ( self->_isKey )
      v4 = 24;
    v5 = objc_retain(*(id *)((char *)&currentNode->super.isa + v4));
    objc_storeStrong((id *)&self->_currentNode, self->_currentNode->_next);
  }
  else
  {
    v5 = 0;
  }
  return objc_autoreleaseReturnValue(v5);
}
