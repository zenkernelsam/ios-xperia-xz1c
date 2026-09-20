// -[DLWGroupManager reorganize] @ 0x10010cc68
void __cdecl -[DLWGroupManager reorganize](DLWGroupManager *self, SEL a2)
{
  id v3; // x19
  void *v4; // x21
  void *v5; // x21
  void *v6; // x0
  void *v7; // x23
  void *v8; // x24
  void *v9; // x25
  void *v10; // x19
  void *v11; // x26
  __int64 v12; // x1
  void *v13; // x26
  void *v14; // x27
  void *v15; // x0
  void *v16; // x28
  __int64 v17; // x22
  void *i; // x20
  __int64 v19; // x19
  void *v20; // x19
  unsigned __int8 v21; // w27
  void *v22; // x19
  void *v23; // [xsp+8h] [xbp-208h]
  DLWGroupManager *v24; // [xsp+10h] [xbp-200h]
  __int64 v25; // [xsp+18h] [xbp-1F8h]
  NSMutableArray *obj; // [xsp+20h] [xbp-1F0h]
  __int64 v27; // [xsp+28h] [xbp-1E8h]
  __int128 v28; // [xsp+30h] [xbp-1E0h] BYREF
  __int128 v29; // [xsp+40h] [xbp-1D0h]
  __int128 v30; // [xsp+50h] [xbp-1C0h]
  __int128 v31; // [xsp+60h] [xbp-1B0h]
  __int128 v32; // [xsp+70h] [xbp-1A0h] BYREF
  __int128 v33; // [xsp+80h] [xbp-190h]
  __int128 v34; // [xsp+90h] [xbp-180h]
  __int128 v35; // [xsp+A0h] [xbp-170h]
  _BYTE v36[128]; // [xsp+B0h] [xbp-160h] BYREF
  _BYTE v37[128]; // [xsp+130h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "all"));
  objc_release(v3);
  if ( v4 && objc_msgSend(v4, "count") )
  {
    v23 = v4;
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "mutableArrayValueForKey:", CFSTR("uuid")));
    v32 = 0u;
    v33 = 0u;
    v34 = 0u;
    v35 = 0u;
    v24 = self;
    obj = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
    v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           obj,
           "countByEnumeratingWithState:objects:count:",
           &v32,
           v37,
           16);
    if ( v6 )
    {
      v7 = v6;
      v27 = *(_QWORD *)v33;
      do
      {
        v8 = 0;
        v25 = __NSArray0__;
        do
        {
          if ( *(_QWORD *)v33 != v27 )
            objc_enumerationMutation(obj);
          v9 = *(void **)(*((_QWORD *)&v32 + 1) + 8LL * (_QWORD)v8);
          v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "items"));
          v11 = objc_msgSend(v10, "count");
          objc_release(v10);
          if ( v11 )
          {
            v13 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v12);
            v28 = 0u;
            v29 = 0u;
            v30 = 0u;
            v31 = 0u;
            v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "items"));
            v15 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v28, v36, 16);
            if ( v15 )
            {
              v16 = v15;
              v17 = *(_QWORD *)v29;
              do
              {
                for ( i = 0; i != v16; i = (char *)i + 1 )
                {
                  if ( *(_QWORD *)v29 != v17 )
                    objc_enumerationMutation(v14);
                  v19 = *(_QWORD *)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)i);
                  if ( (unsigned int)objc_msgSend(v5, "containsObject:", v19) )
                    objc_msgSend(v13, "addObject:", v19);
                }
                v16 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v28, v36, 16);
              }
              while ( v16 );
            }
            objc_release(v14);
            objc_msgSend(v9, "setItems:", v13);
            v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "selected"));
            v21 = (unsigned __int8)objc_msgSend(v13, "containsObject:", v20);
            objc_release(v20);
            if ( (v21 & 1) == 0 )
            {
              v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "firstObject"));
              objc_msgSend(v9, "setSelected:", v22);
              objc_release(v22);
            }
            objc_release(v13);
          }
          else
          {
            objc_msgSend(v9, "setItems:", v25);
          }
          v8 = (char *)v8 + 1;
        }
        while ( v8 != v7 );
        v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               obj,
               "countByEnumeratingWithState:objects:count:",
               &v32,
               v37,
               16);
      }
      while ( v7 );
    }
    objc_release(obj);
    -[DLWGroupManager synchronize](v24, "synchronize");
    objc_release(v5);
    v4 = v23;
  }
  objc_release(v4);
}
