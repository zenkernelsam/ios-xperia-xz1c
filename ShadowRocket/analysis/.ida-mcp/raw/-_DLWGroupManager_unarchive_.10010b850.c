// -[DLWGroupManager unarchive] @ 0x10010b850
void __cdecl -[DLWGroupManager unarchive](DLWGroupManager *self, SEL a2)
{
  id v3; // x21
  NSData *v4; // x20
  id v5; // x0
  void *v6; // x21
  void *v7; // x22
  void *v8; // x22
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x26
  void *v12; // x28
  __int64 v13; // x24
  NSMutableArray *v14; // x25
  id v15; // x24
  void *v16; // x22
  void *v17; // x22
  void *v18; // x22
  void *v19; // x22
  void *v20; // x22
  void *v21; // x22
  void *v22; // x22
  void *v23; // x22
  void *v24; // x22
  void *v25; // x22
  void *v26; // x22
  void *v27; // x22
  __int128 v28; // [xsp+0h] [xbp-120h] BYREF
  __int128 v29; // [xsp+10h] [xbp-110h]
  __int128 v30; // [xsp+20h] [xbp-100h]
  __int128 v31; // [xsp+30h] [xbp-F0h]
  _BYTE v32[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groupsFile](self, "groupsFile"));
  v4 = objc_retainAutoreleasedReturnValue(+[NSData dataWithContentsOfFile:](&OBJC_CLASS___NSData, "dataWithContentsOfFile:", v3));
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSKeyedUnarchiver safe_unarchiveObjectWithData:](
             &OBJC_CLASS___NSKeyedUnarchiver,
             "safe_unarchiveObjectWithData:",
             v4));
    v6 = v5;
    if ( v5 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("groups")));
      objc_release(v7);
      if ( v7 )
      {
        v30 = 0u;
        v31 = 0u;
        v28 = 0u;
        v29 = 0u;
        v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("groups"), 0));
        v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v28, v32, 16);
        if ( v9 )
        {
          v10 = v9;
          v11 = *(_QWORD *)v29;
          do
          {
            v12 = 0;
            do
            {
              if ( *(_QWORD *)v29 != v11 )
                objc_enumerationMutation(v8);
              v13 = *(_QWORD *)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)v12);
              v14 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
              v15 = objc_retainAutoreleasedReturnValue(+[DLWGroup fromDictionary:](&OBJC_CLASS___DLWGroup, "fromDictionary:", v13));
              -[NSMutableArray addObject:](v14, "addObject:", v15);
              objc_release(v15);
              objc_release(v14);
              v12 = (char *)v12 + 1;
            }
            while ( v10 != v12 );
            v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v28, v32, 16);
          }
          while ( v10 );
        }
        objc_release(v8);
      }
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("index")));
      objc_release(v16);
      if ( v16 )
      {
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("index")));
        -[DLWGroupManager setIndex:](self, "setIndex:", objc_msgSend(v17, "integerValue"));
        objc_release(v17);
      }
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("timeout")));
      objc_release(v18);
      if ( v18 )
      {
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("timeout")));
        -[DLWGroupManager setTimeout:](self, "setTimeout:", objc_msgSend(v19, "intValue"));
        objc_release(v19);
      }
      else
      {
        -[DLWGroupManager setTimeout:](self, "setTimeout:", 3);
      }
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("tolerance")));
      objc_release(v20);
      if ( v20 )
      {
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("tolerance")));
        -[DLWGroupManager setTolerance:](self, "setTolerance:", objc_msgSend(v21, "intValue"));
        objc_release(v21);
      }
      else
      {
        -[DLWGroupManager setTolerance:](self, "setTolerance:", 100);
      }
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("interval")));
      objc_release(v22);
      if ( v22 )
      {
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("interval")));
        -[DLWGroupManager setInterval:](self, "setInterval:", objc_msgSend(v23, "intValue"));
        objc_release(v23);
      }
      else
      {
        -[DLWGroupManager setInterval:](self, "setInterval:", 600);
      }
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("url")));
      objc_release(v24);
      if ( v24 )
      {
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("url")));
        -[DLWGroupManager setUrl:](self, "setUrl:", v25);
        objc_release(v25);
      }
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("enabled")));
      objc_release(v26);
      if ( v26 )
      {
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("enabled")));
        -[DLWGroupManager setEnabled:](self, "setEnabled:", objc_msgSend(v27, "boolValue"));
        objc_release(v27);
      }
      -[DLWGroupManager setChecksum:](self, "setChecksum:", objc_msgSend(v6, "fnv1a32"));
    }
    objc_release(v6);
  }
  objc_release(v4);
}
