// -[DLWMkcpAckList clear:] @ 0x10044aea4
void __cdecl -[DLWMkcpAckList clear:](DLWMkcpAckList *self, SEL a2, unsigned int a3)
{
  NSMutableArray *v5; // x20
  void *v6; // x22
  unsigned __int64 v7; // x20
  unsigned __int64 v8; // x22
  NSMutableArray *v9; // x23
  void *v10; // x24
  unsigned int v11; // w25
  NSMutableArray *v12; // x23
  NSMutableArray *v13; // x24
  void *v14; // x25
  NSMutableArray *v15; // x23
  NSMutableArray *v16; // x24
  void *v17; // x25
  NSMutableArray *v18; // x23
  NSMutableArray *v19; // x24
  void *v20; // x25
  NSMutableArray *v21; // x23
  void *v22; // x24
  NSMutableArray *v23; // x21
  void *v24; // x22
  NSMutableArray *v25; // x21
  char *v26; // x22
  NSMutableArray *v27; // x21
  NSMutableArray *v28; // x21
  NSMutableArray *v29; // x21

  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
  v6 = -[NSMutableArray count](v5, "count");
  objc_release(v5);
  v7 = 0;
  if ( v6 )
  {
    v8 = 0;
    do
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v9, "objectAtIndexedSubscript:", v8));
      v11 = (unsigned int)objc_msgSend(v10, "unsignedIntValue");
      objc_release(v10);
      objc_release(v9);
      if ( v11 >= a3 )
      {
        if ( v8 != v7 )
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
          v13 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
          v14 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v13, "objectAtIndexedSubscript:", v8));
          -[NSMutableArray replaceObjectAtIndex:withObject:](v12, "replaceObjectAtIndex:withObject:", v7, v14);
          objc_release(v14);
          objc_release(v13);
          objc_release(v12);
          v15 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList timestamps](self, "timestamps"));
          v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList timestamps](self, "timestamps"));
          v17 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v16, "objectAtIndexedSubscript:", v8));
          -[NSMutableArray replaceObjectAtIndex:withObject:](v15, "replaceObjectAtIndex:withObject:", v7, v17);
          objc_release(v17);
          objc_release(v16);
          objc_release(v15);
          v18 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList nextFlush](self, "nextFlush"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList nextFlush](self, "nextFlush"));
          v20 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v19, "objectAtIndexedSubscript:", v8));
          -[NSMutableArray replaceObjectAtIndex:withObject:](v18, "replaceObjectAtIndex:withObject:", v7, v20);
          objc_release(v20);
          objc_release(v19);
          objc_release(v18);
        }
        ++v7;
      }
      ++v8;
      v21 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
      v22 = -[NSMutableArray count](v21, "count");
      objc_release(v21);
    }
    while ( v8 < (unsigned __int64)v22 );
  }
  v23 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
  v24 = -[NSMutableArray count](v23, "count");
  objc_release(v23);
  if ( v7 < (unsigned __int64)v24 )
  {
    v25 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
    v26 = (char *)-[NSMutableArray count](v25, "count") - v7;
    objc_release(v25);
    v27 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
    -[NSMutableArray removeObjectsInRange:](v27, "removeObjectsInRange:", v7, v26);
    objc_release(v27);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList timestamps](self, "timestamps"));
    -[NSMutableArray removeObjectsInRange:](v28, "removeObjectsInRange:", v7, v26);
    objc_release(v28);
    v29 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList nextFlush](self, "nextFlush"));
    -[NSMutableArray removeObjectsInRange:](v29, "removeObjectsInRange:", v7, v26);
    objc_release(v29);
    -[DLWMkcpAckList setDirty:](self, "setDirty:", 1);
  }
}
