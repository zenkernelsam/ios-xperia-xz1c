// -[DLWLogicalRule parseIndexSet:] @ 0x100173410
void __cdecl -[DLWLogicalRule parseIndexSet:](DLWLogicalRule *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x1
  void *v6; // x21
  void *v7; // x22
  void *v8; // x23
  __int64 v9; // x2
  void *v10; // x22
  void *v11; // x0
  void *v12; // x23
  void *v13; // x22
  int v14; // w0
  __int64 v15; // x3
  void *v16; // x23
  int v17; // w0
  void *v18; // x0
  __int64 v19; // x2
  void *v20; // x24
  void *v21; // x25
  signed int v22; // w23
  void *v23; // x25
  void *v24; // x26
  signed int v25; // w24
  int v26; // w8
  void *v27; // x0
  void *v28; // x23
  __int64 v29; // x25
  void *i; // x26
  void *v31; // x24
  __int128 v32; // [xsp+0h] [xbp-120h] BYREF
  __int128 v33; // [xsp+10h] [xbp-110h]
  __int128 v34; // [xsp+20h] [xbp-100h]
  __int128 v35; // [xsp+30h] [xbp-F0h]
  _BYTE v36[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v5);
  if ( !(unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR(">=")) )
  {
    if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR(">")) )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", 1));
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "dlw_stripSpace"));
      objc_release(v10);
      v9 = (int)((unsigned int)objc_msgSend(v8, "intValue") + 1);
      goto LABEL_5;
    }
    if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("<=")) )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", 2));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "dlw_stripSpace"));
      objc_release(v12);
      v14 = (unsigned int)objc_msgSend(v13, "intValue");
      if ( v14 >= 2 )
      {
        v15 = (unsigned int)v14;
LABEL_12:
        v18 = v6;
        v19 = 0;
LABEL_13:
        objc_msgSend(v18, "addIndexesInRange:", v19, v15);
      }
    }
    else if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("<")) )
    {
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", 1));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "dlw_stripSpace"));
      objc_release(v16);
      v17 = (unsigned int)objc_msgSend(v13, "intValue");
      if ( v17 >= 2 )
      {
        v15 = (unsigned int)(v17 - 1);
        goto LABEL_12;
      }
    }
    else
    {
      if ( !(unsigned int)objc_msgSend(v4, "containsString:", CFSTR("-")) )
      {
        if ( !(unsigned int)objc_msgSend(v4, "containsString:", CFSTR("/")) )
        {
          objc_msgSend(v6, "addIndex:", (int)objc_msgSend(v4, "intValue"));
          goto LABEL_16;
        }
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR("/")));
        v32 = 0u;
        v33 = 0u;
        v34 = 0u;
        v35 = 0u;
        v27 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v32, v36, 16);
        if ( v27 )
        {
          v28 = v27;
          v29 = *(_QWORD *)v33;
          do
          {
            for ( i = 0; i != v28; i = (char *)i + 1 )
            {
              if ( *(_QWORD *)v33 != v29 )
                objc_enumerationMutation(v13);
              v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v32 + 1) + 8LL * (_QWORD)i), "dlw_stripSpace"));
              objc_msgSend(v6, "addIndex:", (int)objc_msgSend(v31, "intValue"));
              objc_release(v31);
            }
            v28 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v32, v36, 16);
          }
          while ( v28 );
        }
        goto LABEL_14;
      }
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR("-")));
      if ( objc_msgSend(v13, "count") == (void *)2 )
      {
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "objectAtIndexedSubscript:", 0));
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "dlw_stripSpace"));
        v22 = (unsigned int)objc_msgSend(v21, "intValue");
        objc_release(v21);
        objc_release(v20);
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "objectAtIndexedSubscript:", 1));
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "dlw_stripSpace"));
        v25 = (unsigned int)objc_msgSend(v24, "intValue");
        objc_release(v24);
        objc_release(v23);
        v26 = v25 - v22;
        if ( v25 <= v22 )
        {
          if ( v25 >= v22 )
          {
            objc_msgSend(v6, "addIndex:", v22);
            goto LABEL_14;
          }
          v19 = v25;
          v26 = v22 - v25;
        }
        else
        {
          v19 = v22;
        }
        v15 = v26 + 1;
        v18 = v6;
        goto LABEL_13;
      }
    }
LABEL_14:
    v11 = v13;
    goto LABEL_15;
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", 2));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "dlw_stripSpace"));
  objc_release(v7);
  v9 = (int)objc_msgSend(v8, "intValue");
LABEL_5:
  objc_msgSend(v6, "addIndexesInRange:", v9, 0xFFFF);
  v11 = v8;
LABEL_15:
  objc_release(v11);
LABEL_16:
  -[DLWLogicalRule setIndexSet:](self, "setIndexSet:", v6);
  objc_release(v6);
  objc_release(v4);
}
