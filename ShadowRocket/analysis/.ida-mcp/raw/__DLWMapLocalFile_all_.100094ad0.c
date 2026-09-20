// +[DLWMapLocalFile all] @ 0x100094ad0
id __cdecl +[DLWMapLocalFile all](id a1, SEL a2)
{
  __int64 v2; // x0
  __int64 v3; // x1
  char v4; // w8
  char **v5; // x20
  void *v6; // x23
  void *v7; // x24
  id v8; // x0
  const __CFString *v9; // x2
  void *v10; // x25
  void *v11; // x23
  void *v12; // x24
  void *v13; // x24
  void *v14; // x24
  void *v15; // x25
  void *v16; // x0
  void *v17; // x25
  __int64 v18; // x19
  void *i; // x21
  __int64 v20; // x27
  void *v21; // x26
  char **v22; // x22
  void *v23; // x28
  unsigned int v24; // w20
  char v25; // w24
  __int64 v26; // x1
  void *v27; // x28
  void *v28; // x20
  NSString *v29; // x20
  void *v31; // [xsp+8h] [xbp-1D8h]
  id obj; // [xsp+10h] [xbp-1D0h]
  char v33; // [xsp+18h] [xbp-1C8h]
  char v34; // [xsp+1Fh] [xbp-1C1h] BYREF
  __int128 v35; // [xsp+20h] [xbp-1C0h] BYREF
  __int128 v36; // [xsp+30h] [xbp-1B0h]
  __int128 v37; // [xsp+40h] [xbp-1A0h]
  __int128 v38; // [xsp+50h] [xbp-190h]
  stat v39; // [xsp+60h] [xbp-180h] BYREF
  __int64 v40; // [xsp+F0h] [xbp-F0h] BYREF
  _BYTE v41[128]; // [xsp+F8h] [xbp-E8h] BYREF

  v2 = objc_opt_new(&OBJC_CLASS___NSMutableArray, a2);
  v31 = (void *)v2;
  v4 = 1;
  v5 = &selRef_udpTransportReadData_state_;
  do
  {
    v33 = v4;
    if ( (v4 & 1) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5[341], "defaultManager"));
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "URLForUbiquityContainerIdentifier:", 0));
      objc_release(v6);
      if ( !v7 )
        goto LABEL_22;
      v8 = v7;
      v9 = CFSTR("Documents/MapLocal");
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v2, v3));
      v7 = v8;
      v9 = CFSTR("MapLocal");
    }
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "URLByAppendingPathComponent:", v9));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "path"));
    objc_release(v10);
    objc_release(v7);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5[341], "defaultManager"));
    LOBYTE(v10) = (unsigned __int8)objc_msgSend(v12, "fileExistsAtPath:", v11);
    objc_release(v12);
    if ( ((unsigned __int8)v10 & 1) == 0 )
    {
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5[341], "defaultManager"));
      v40 = 0;
      objc_msgSend(v13, "createDirectoryAtPath:withIntermediateDirectories:attributes:error:", v11, 1, 0, &v40);
      objc_release(v13);
    }
    memset(&v39, 0, sizeof(v39));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5[341], "defaultManager"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "enumeratorAtPath:", v11));
    objc_release(v14);
    v37 = 0u;
    v38 = 0u;
    v35 = 0u;
    v36 = 0u;
    obj = objc_retain(v15);
    v16 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v35, v41, 16);
    if ( v16 )
    {
      v17 = v16;
      v18 = *(_QWORD *)v36;
      do
      {
        for ( i = 0; i != v17; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v36 != v18 )
            objc_enumerationMutation(obj);
          v20 = *(_QWORD *)(*((_QWORD *)&v35 + 1) + 8LL * (_QWORD)i);
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "stringByAppendingPathComponent:", v20));
          v22 = v5;
          v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5[341], "defaultManager"));
          v24 = (unsigned int)objc_msgSend(v23, "fileExistsAtPath:isDirectory:", v21, &v34);
          v25 = v34;
          objc_release(v23);
          if ( v24 && (v25 & 1) == 0 )
          {
            v27 = (void *)objc_opt_new(&OBJC_CLASS___DLWMapLocalFile, v26);
            objc_msgSend(v27, "setPath:", v21);
            v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "path"));
            stat((const char *)objc_msgSend(objc_retainAutorelease(v28), "fileSystemRepresentation"), &v39);
            objc_release(v28);
            if ( (v33 & 1) != 0 )
            {
              v29 = objc_retainAutoreleasedReturnValue(
                      +[NSString stringWithFormat:](
                        &OBJC_CLASS___NSString,
                        "stringWithFormat:",
                        CFSTR("MapLocal/%@"),
                        v20));
              objc_msgSend(v27, "setName:", v29);
              objc_release(v29);
            }
            else
            {
              objc_msgSend(v27, "setName:", v20);
            }
            objc_msgSend(v27, "setIsCloud:", v33 & 1);
            objc_msgSend(v27, "setSize:", v39.st_size);
            objc_msgSend(v31, "addObject:", v27);
            objc_release(v27);
          }
          objc_release(v21);
          v5 = v22;
        }
        v17 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v35, v41, 16);
      }
      while ( v17 );
    }
    objc_release(obj);
    objc_release(obj);
    objc_release(v11);
LABEL_22:
    v4 = 0;
  }
  while ( (v33 & 1) != 0 );
  objc_msgSend(v31, "sortUsingComparator:", &stru_10071A408);
  return objc_autoreleaseReturnValue(v31);
}
