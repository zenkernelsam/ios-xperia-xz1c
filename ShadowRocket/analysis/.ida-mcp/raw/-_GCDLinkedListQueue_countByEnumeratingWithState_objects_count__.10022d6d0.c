// -[GCDLinkedListQueue countByEnumeratingWithState:objects:count:] @ 0x10022d6d0
unsigned __int64 __cdecl -[GCDLinkedListQueue countByEnumeratingWithState:objects:count:](
        GCDLinkedListQueue *self,
        SEL a2,
        $9DEB29C73E9E61DF8785D98E94068EA9 *a3,
        id *a4,
        unsigned __int64 a5)
{
  GCDLinkedListNode *head; // x22
  GCDLinkedListNode *v9; // x23
  unsigned __int64 v10; // x22
  bool v11; // zf
  GCDLinkedListNode *v12; // x24

  if ( a3->var0 )
  {
    head = (GCDLinkedListNode *)a3->var3[0];
  }
  else
  {
    a3->var0 = 1;
    a3->var1 = a4;
    a3->var2 = &self->_mutations;
    head = self->_head;
    a3->var3[0] = (unsigned __int64)head;
  }
  v9 = objc_retain(head);
  v11 = head == 0;
  v10 = 0;
  v11 = v11 || a5 == 0;
  if ( !v11 )
  {
    do
    {
      v12 = v9;
      a4[v10] = objc_unsafeClaimAutoreleasedReturnValue(-[GCDLinkedListNode value](v9, "value"));
      v9 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v9, "next"));
      objc_release(v12);
      ++v10;
    }
    while ( v9 && v10 < a5 );
  }
  a3->var3[0] = (unsigned __int64)v9;
  objc_release(v9);
  return v10;
}
