// -[DLWMkcpAckList flush:rto:] @ 0x10044b1a0
void __cdecl -[DLWMkcpAckList flush:rto:](DLWMkcpAckList *self, SEL a2, unsigned int a3, unsigned int a4)
{
  NSMutableArray *v7; // x20
  DLWMkcpAckSegment *v8; // x20
  NSMutableArray *v9; // x22
  void *v10; // x24
  unsigned __int64 v11; // x22
  unsigned int v12; // w28
  NSMutableArray *v13; // x24
  void *v14; // x25
  void *v15; // x23
  NSMutableArray *v16; // x24
  void *v17; // x25
  unsigned int v18; // w26
  NSMutableArray *v19; // x25
  void *v20; // x27
  void *v21; // x24
  NSMutableArray *v22; // x23
  void *v23; // x24
  NSMutableArray *v24; // x23
  NSMutableArray *v25; // x24
  void *v26; // x25
  NSNumber *v27; // x23
  NSMutableArray *v28; // x24
  DLWMkcpConnection *v29; // x23
  DLWMkcpAckSegment *v30; // x23
  NSMutableArray *v31; // x23
  void *v32; // x24
  NSMutableArray *v33; // x21
  void *v34; // x0
  void *v35; // x22
  __int64 v36; // x24
  __int64 v37; // x25
  void *v38; // x23
  DLWMkcpConnection *v39; // x21
  __int128 v40; // [xsp+0h] [xbp-120h] BYREF
  __int128 v41; // [xsp+10h] [xbp-110h]
  __int128 v42; // [xsp+20h] [xbp-100h]
  __int128 v43; // [xsp+30h] [xbp-F0h]
  _BYTE v44[128]; // [xsp+40h] [xbp-E0h] BYREF

  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList flushCandidates](self, "flushCandidates"));
  -[NSMutableArray removeAllObjects](v7, "removeAllObjects");
  objc_release(v7);
  v8 = +[DLWMkcpAckSegment new](&OBJC_CLASS___DLWMkcpAckSegment, "new");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
  v10 = -[NSMutableArray count](v9, "count");
  objc_release(v9);
  if ( v10 )
  {
    v11 = 0;
    if ( a4 >> 1 <= 0x14 )
      v12 = 20;
    else
      v12 = a4 >> 1;
    do
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v13, "objectAtIndexedSubscript:", v11));
      v15 = objc_msgSend(v14, "unsignedIntValue");
      objc_release(v14);
      objc_release(v13);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList nextFlush](self, "nextFlush"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v16, "objectAtIndexedSubscript:", v11));
      v18 = (unsigned int)objc_msgSend(v17, "unsignedIntValue");
      objc_release(v17);
      objc_release(v16);
      v19 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList timestamps](self, "timestamps"));
      v20 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v19, "objectAtIndexedSubscript:", v11));
      v21 = objc_msgSend(v20, "unsignedIntValue");
      objc_release(v20);
      objc_release(v19);
      if ( v18 <= a3 )
      {
        -[DLWMkcpAckSegment putNumber:](v8, "putNumber:", v15);
        -[DLWMkcpAckSegment putTimestamp:](v8, "putTimestamp:", v21);
        v27 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v12 + a3));
        v28 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList nextFlush](self, "nextFlush"));
        -[NSMutableArray setObject:atIndexedSubscript:](v28, "setObject:atIndexedSubscript:", v27, v11);
        objc_release(v28);
        objc_release(v27);
        if ( -[DLWMkcpAckSegment isFull](v8, "isFull") )
        {
          v29 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList connection](self, "connection"));
          -[DLWMkcpConnection writeSegment:](v29, "writeSegment:", v8);
          objc_release(v29);
          v30 = +[DLWMkcpAckSegment new](&OBJC_CLASS___DLWMkcpAckSegment, "new");
          objc_release(v8);
          -[DLWMkcpAckList setDirty:](self, "setDirty:", 0);
          v8 = v30;
        }
      }
      else
      {
        v22 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList flushCandidates](self, "flushCandidates"));
        v23 = -[NSMutableArray count](v22, "count");
        objc_release(v22);
        if ( (unsigned __int64)v23 <= 0x7F )
        {
          v24 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList flushCandidates](self, "flushCandidates"));
          v25 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
          v26 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v25, "objectAtIndexedSubscript:", v11));
          -[NSMutableArray addObject:](v24, "addObject:", v26);
          objc_release(v26);
          objc_release(v25);
          objc_release(v24);
        }
      }
      ++v11;
      v31 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
      v32 = -[NSMutableArray count](v31, "count");
      objc_release(v31);
    }
    while ( v11 < (unsigned __int64)v32 );
  }
  if ( -[DLWMkcpAckList dirty](self, "dirty") || !-[DLWMkcpAckSegment isEmpty](v8, "isEmpty") )
  {
    v42 = 0u;
    v43 = 0u;
    v40 = 0u;
    v41 = 0u;
    v33 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList flushCandidates](self, "flushCandidates", 0));
    v34 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
            v33,
            "countByEnumeratingWithState:objects:count:",
            &v40,
            v44,
            16);
    if ( v34 )
    {
      v35 = v34;
      v36 = *(_QWORD *)v41;
LABEL_15:
      v37 = 0;
      while ( 1 )
      {
        if ( *(_QWORD *)v41 != v36 )
          objc_enumerationMutation(v33);
        v38 = objc_msgSend(*(id *)(*((_QWORD *)&v40 + 1) + 8 * v37), "unsignedIntValue");
        if ( -[DLWMkcpAckSegment isFull](v8, "isFull") )
          break;
        -[DLWMkcpAckSegment putNumber:](v8, "putNumber:", v38);
        if ( v35 == (void *)++v37 )
        {
          v35 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                  v33,
                  "countByEnumeratingWithState:objects:count:",
                  &v40,
                  v44,
                  16);
          if ( v35 )
            goto LABEL_15;
          break;
        }
      }
    }
    objc_release(v33);
    v39 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList connection](self, "connection"));
    -[DLWMkcpConnection writeSegment:](v39, "writeSegment:", v8);
    objc_release(v39);
    -[DLWMkcpAckList setDirty:](self, "setDirty:", 0);
  }
  objc_release(v8);
}
