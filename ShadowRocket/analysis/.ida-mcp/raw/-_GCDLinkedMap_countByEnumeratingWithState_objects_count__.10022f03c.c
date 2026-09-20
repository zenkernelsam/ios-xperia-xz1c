// -[GCDLinkedMap countByEnumeratingWithState:objects:count:] @ 0x10022f03c
unsigned __int64 __cdecl -[GCDLinkedMap countByEnumeratingWithState:objects:count:](
        GCDLinkedMap *self,
        SEL a2,
        $9DEB29C73E9E61DF8785D98E94068EA9 *a3,
        id *a4,
        unsigned __int64 a5)
{
  _GCDLinkedMapNode *head; // x22
  _GCDLinkedMapNode *v9; // x0
  _GCDLinkedMapNode *v10; // x23
  unsigned __int64 v11; // x22
  bool v12; // zf
  _GCDLinkedMapNode *v13; // x24
  bool v14; // cf

  if ( a3->var0 )
  {
    head = (_GCDLinkedMapNode *)a3->var3[0];
  }
  else
  {
    a3->var0 = 1;
    a3->var1 = a4;
    a3->var2 = &self->_mutations;
    head = self->_map->_head;
    a3->var3[0] = (unsigned __int64)head;
  }
  v9 = objc_retain(head);
  v10 = v9;
  v12 = head == 0;
  v11 = 0;
  v12 = v12 || a5 == 0;
  if ( !v12 )
  {
    v13 = v9;
    do
    {
      a4[v11] = v13->_key;
      v10 = objc_retain(v13->_next);
      objc_release(v13);
      ++v11;
      if ( v10 )
        v14 = v11 >= a5;
      else
        v14 = 1;
      v13 = v10;
    }
    while ( !v14 );
  }
  a3->var3[0] = (unsigned __int64)v10;
  objc_release(v10);
  return v11;
}
