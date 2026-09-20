// -[DLWScriptHttpApiBridge call:path:params:callback:] @ 0x100102ab8
void __cdecl -[DLWScriptHttpApiBridge call:path:params:callback:](
        DLWScriptHttpApiBridge *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v9; // x27
  id v10; // x28
  id v11; // x24
  id v12; // x0
  void *v13; // x21
  void *v14; // x20
  void *v15; // x23
  void *v16; // x19
  void *v17; // x22
  __int64 v18; // x1
  id v19; // x26
  void *v20; // x0
  void *v21; // x28
  __int64 v22; // x21
  void *i; // x24
  void *v24; // x19
  void *v25; // x20
  void *v26; // x25
  void *v27; // x22
  void *v28; // x25
  JSManagedValue *v29; // x19
  DLWScriptHttpApi *v30; // x20
  void *v31; // x22
  void *v32; // x24
  void *v33; // x26
  JSManagedValue *v34; // x19
  id v35; // [xsp+8h] [xbp-178h]
  void *v36; // [xsp+10h] [xbp-170h]
  void *v37; // [xsp+18h] [xbp-168h]
  id v38; // [xsp+20h] [xbp-160h]
  id v39; // [xsp+30h] [xbp-150h]
  id v40; // [xsp+30h] [xbp-150h]
  _QWORD v41[4]; // [xsp+38h] [xbp-148h] BYREF
  id v42; // [xsp+58h] [xbp-128h]
  __int128 v43; // [xsp+60h] [xbp-120h] BYREF
  __int128 v44; // [xsp+70h] [xbp-110h]
  __int128 v45; // [xsp+80h] [xbp-100h]
  __int128 v46; // [xsp+90h] [xbp-F0h]
  _BYTE v47[128]; // [xsp+A0h] [xbp-E0h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v12 = objc_retain(objc_retain(a6));
  v13 = v12;
  if ( v12
    && ((unsigned int)objc_msgSend(v12, "isUndefined") & 1) == 0
    && ((unsigned int)objc_msgSend(v13, "isNull") & 1) == 0 )
  {
    if ( ((unsigned int)objc_msgSend(v11, "isString") & 1) == 0 )
    {
      if ( !v11
        || ((unsigned int)objc_msgSend(v11, "isNull") & 1) != 0
        || ((unsigned int)objc_msgSend(v11, "isUndefined") & 1) != 0 )
      {
        v15 = 0;
      }
      else
      {
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "toDictionary"));
      }
      v28 = v13;
      goto LABEL_20;
    }
    v14 = v11;
    v11 = v13;
    goto LABEL_5;
  }
  objc_release(v13);
  v14 = 0;
  v15 = 0;
  if ( (unsigned int)objc_msgSend(0, "isString") )
  {
LABEL_5:
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "toString"));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "componentsSeparatedByString:", CFSTR("&")));
    objc_release(v16);
    if ( objc_msgSend(v17, "count") )
    {
      v36 = v14;
      v37 = v13;
      v39 = v11;
      v38 = v10;
      v15 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v18);
      v43 = 0u;
      v44 = 0u;
      v45 = 0u;
      v46 = 0u;
      v35 = v17;
      v19 = objc_retain(v17);
      v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v43, v47, 16);
      if ( v20 )
      {
        v21 = v20;
        v22 = *(_QWORD *)v44;
        do
        {
          for ( i = 0; i != v21; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v44 != v22 )
              objc_enumerationMutation(v19);
            v24 = objc_retainAutoreleasedReturnValue(
                    objc_msgSend(
                      *(id *)(*((_QWORD *)&v43 + 1) + 8LL * (_QWORD)i),
                      "componentsSeparatedByString:",
                      CFSTR("=")));
            if ( objc_msgSend(v24, "count") == (void *)2 )
            {
              v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "objectAtIndexedSubscript:", 1));
              v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "stringByRemovingPercentEncoding"));
              v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "objectAtIndexedSubscript:", 0));
              objc_msgSend(v15, "setObject:forKeyedSubscript:", v26, v27);
              objc_release(v27);
              objc_release(v26);
              objc_release(v25);
            }
            objc_release(v24);
          }
          v21 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v43, v47, 16);
        }
        while ( v21 );
      }
      objc_release(v19);
      v10 = v38;
      v14 = v36;
      v13 = v37;
      v11 = v39;
      v17 = v35;
    }
    else
    {
      v15 = 0;
    }
    objc_release(v17);
  }
  if ( !v11 )
  {
    v28 = 0;
    goto LABEL_25;
  }
  v28 = v11;
  v11 = v14;
LABEL_20:
  if ( !(unsigned int)objc_msgSend(v28, "isObject")
    || ((unsigned int)objc_msgSend(v28, "isNull") & 1) != 0
    || ((unsigned int)objc_msgSend(v28, "isUndefined") & 1) != 0 )
  {
    v14 = v11;
  }
  else
  {
    v29 = objc_retainAutoreleasedReturnValue(+[JSManagedValue managedValueWithValue:](&OBJC_CLASS___JSManagedValue, "managedValueWithValue:", v28));
    v30 = objc_retainAutoreleasedReturnValue(+[DLWScriptHttpApi sharedInstance](&OBJC_CLASS___DLWScriptHttpApi, "sharedInstance"));
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "toString"));
    v40 = v11;
    v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "toString"));
    if ( v15 )
      v33 = v15;
    else
      v33 = (void *)__NSDictionary0__;
    v41[0] = _NSConcreteStackBlock;
    v41[1] = 3254779904LL;
    v41[2] = sub_100102EFC;
    v41[3] = &unk_10071B9E0;
    v42 = v29;
    v34 = objc_retain(v29);
    -[DLWScriptHttpApi execute:path:params:callback:](v30, "execute:path:params:callback:", v31, v32, v33, v41);
    objc_release(v32);
    objc_release(v31);
    objc_release(v30);
    objc_release(v42);
    objc_release(v34);
    v14 = v40;
  }
LABEL_25:
  objc_release(v28);
  objc_release(v15);
  objc_release(v13);
  objc_release(v14);
  objc_release(v10);
  objc_release(v9);
}
