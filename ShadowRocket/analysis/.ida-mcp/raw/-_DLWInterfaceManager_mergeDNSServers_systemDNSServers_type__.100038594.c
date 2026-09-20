// -[DLWInterfaceManager mergeDNSServers:systemDNSServers:type:] @ 0x100038594
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWInterfaceManager mergeDNSServers:systemDNSServers:type:](
        DLWInterfaceManager *self,
        SEL a2,
        id a3,
        id a4,
        int a5)
{
  __int64 v5; // x24
  id v8; // x20
  void *v9; // x0
  __int64 v10; // x1
  id v11; // x22
  __int64 v12; // x1
  void *v13; // x23
  void *v14; // x0
  void *v15; // x25
  __int64 v16; // x27
  void *v17; // x26
  void *v18; // x19
  id v19; // x28
  void *v20; // x0
  void *v21; // x19
  __int64 v22; // x25
  void *i; // x27
  __int64 v24; // x20
  id v25; // x0
  void *v26; // x20
  id v27; // x0
  void *v28; // x0
  void *v29; // x19
  void *v30; // x20
  unsigned int v31; // w25
  void *v32; // x0
  void *v33; // x0
  id v34; // x24
  void *v35; // x0
  void *v36; // x19
  __int64 v37; // x25
  void *j; // x26
  id v39; // x0
  void *v40; // x20
  id v42; // [xsp+8h] [xbp-2C8h]
  __int64 v43; // [xsp+10h] [xbp-2C0h]
  void *v44; // [xsp+18h] [xbp-2B8h]
  id obj; // [xsp+20h] [xbp-2B0h]
  id v46; // [xsp+28h] [xbp-2A8h]
  __int128 v47; // [xsp+30h] [xbp-2A0h] BYREF
  __int128 v48; // [xsp+40h] [xbp-290h]
  __int128 v49; // [xsp+50h] [xbp-280h]
  __int128 v50; // [xsp+60h] [xbp-270h]
  __int128 v51; // [xsp+70h] [xbp-260h] BYREF
  __int128 v52; // [xsp+80h] [xbp-250h]
  __int128 v53; // [xsp+90h] [xbp-240h]
  __int128 v54; // [xsp+A0h] [xbp-230h]
  __int128 v55; // [xsp+B0h] [xbp-220h] BYREF
  __int128 v56; // [xsp+C0h] [xbp-210h]
  __int128 v57; // [xsp+D0h] [xbp-200h]
  __int128 v58; // [xsp+E0h] [xbp-1F0h]
  _BYTE v59[128]; // [xsp+F0h] [xbp-1E0h] BYREF
  _BYTE v60[128]; // [xsp+170h] [xbp-160h] BYREF
  _BYTE v61[128]; // [xsp+1F0h] [xbp-E0h] BYREF

  v5 = *(_QWORD *)&a5;
  v8 = objc_retain(a3);
  v46 = objc_retain(a4);
  v9 = objc_msgSend(v8, "count");
  if ( (_DWORD)v5 && !v9 )
  {
    v11 = objc_retain(__NSArray0__);
    goto LABEL_45;
  }
  v11 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v10);
  v13 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v12);
  v55 = 0u;
  v56 = 0u;
  v57 = 0u;
  v58 = 0u;
  v42 = v8;
  obj = objc_retain(v8);
  v14 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v55, v61, 16);
  if ( !v14 )
    goto LABEL_32;
  v15 = v14;
  v16 = *(_QWORD *)v56;
  v43 = *(_QWORD *)v56;
  do
  {
    v17 = 0;
    v44 = v15;
    do
    {
      if ( *(_QWORD *)v56 != v16 )
        objc_enumerationMutation(obj);
      v18 = *(void **)(*((_QWORD *)&v55 + 1) + 8LL * (_QWORD)v17);
      if ( (unsigned int)objc_msgSend(v18, "isEqualToString:", CFSTR("system")) )
      {
        v53 = 0u;
        v54 = 0u;
        v51 = 0u;
        v52 = 0u;
        v19 = objc_retain(v46);
        v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v51, v60, 16);
        if ( v20 )
        {
          v21 = v20;
          v22 = *(_QWORD *)v52;
          do
          {
            for ( i = 0; i != v21; i = (char *)i + 1 )
            {
              if ( *(_QWORD *)v52 != v22 )
                objc_enumerationMutation(v19);
              v24 = *(_QWORD *)(*((_QWORD *)&v51 + 1) + 8LL * (_QWORD)i);
              if ( ((unsigned int)objc_msgSend(v13, "containsObject:", v24) & 1) == 0 )
              {
                objc_msgSend(v13, "addObject:", v24);
                v25 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager addDNSAddress:to:type:](self, "addDNSAddress:to:type:", v24, v11, v5));
                v26 = v25;
                if ( v25 )
                  objc_msgSend(v25, "setIsSystem:", 1);
                objc_release(v26);
              }
            }
            v21 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v51, v60, 16);
          }
          while ( v21 );
          v16 = v43;
          goto LABEL_22;
        }
        goto LABEL_23;
      }
      if ( ((unsigned int)objc_msgSend(v13, "containsObject:", v18) & 1) == 0 )
      {
        objc_msgSend(v13, "addObject:", v18);
        v27 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager addDNSAddress:to:type:](self, "addDNSAddress:to:type:", v18, v11, v5));
        v19 = v27;
        if ( v27 )
        {
          v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "host"));
          if ( v28 )
          {
            v29 = v28;
            v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "host"));
            v31 = (unsigned int)objc_msgSend(v46, "containsObject:", v30);
            objc_release(v30);
            objc_release(v29);
            if ( v31 )
              objc_msgSend(v19, "setIsSystem:", 1);
LABEL_22:
            v15 = v44;
          }
        }
LABEL_23:
        objc_release(v19);
      }
      v17 = (char *)v17 + 1;
    }
    while ( v17 != v15 );
    v32 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v55, v61, 16);
    v15 = v32;
  }
  while ( v32 );
LABEL_32:
  objc_release(obj);
  v33 = objc_msgSend(v11, "count");
  if ( !(_DWORD)v5 && !v33 )
  {
    v49 = 0u;
    v50 = 0u;
    v47 = 0u;
    v48 = 0u;
    v34 = objc_retain(v46);
    v35 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v47, v59, 16);
    if ( v35 )
    {
      v36 = v35;
      v37 = *(_QWORD *)v48;
      do
      {
        for ( j = 0; j != v36; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v48 != v37 )
            objc_enumerationMutation(v34);
          v39 = objc_retainAutoreleasedReturnValue(
                  -[DLWInterfaceManager addDNSAddress:to:type:](
                    self,
                    "addDNSAddress:to:type:",
                    *(_QWORD *)(*((_QWORD *)&v47 + 1) + 8LL * (_QWORD)j),
                    v11,
                    0));
          v40 = v39;
          if ( v39 )
            objc_msgSend(v39, "setIsSystem:", 1);
          objc_release(v40);
        }
        v36 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v47, v59, 16);
      }
      while ( v36 );
    }
    objc_release(v34);
  }
  objc_release(v13);
  v8 = v42;
LABEL_45:
  objc_release(v46);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
