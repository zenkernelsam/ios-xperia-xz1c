// -[DLWTailscaleSocket addMagicDNSRecord:nodeName:normalizedDomains:records:] @ 0x100138c24
void __cdecl -[DLWTailscaleSocket addMagicDNSRecord:nodeName:normalizedDomains:records:](
        DLWTailscaleSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v9; // x19
  id v10; // x20
  id v11; // x0
  void *v12; // x21
  id v13; // x22
  void *v14; // x0
  void *v15; // x23
  id v16; // x2
  void *v17; // x19
  void *v18; // x23
  void *v19; // x0
  void *v20; // x19
  id v21; // x2
  id v22; // x24
  void *v23; // x0
  void *v24; // x26
  __int64 v25; // x20
  void *i; // x19
  NSString *v27; // x27
  void *v28; // x0
  void *v29; // x28
  id v30; // x2
  id v31; // [xsp+20h] [xbp-130h]
  id v32; // [xsp+28h] [xbp-128h]
  __int128 v33; // [xsp+30h] [xbp-120h] BYREF
  __int128 v34; // [xsp+40h] [xbp-110h]
  __int128 v35; // [xsp+50h] [xbp-100h]
  __int128 v36; // [xsp+60h] [xbp-F0h]
  _BYTE v37[128]; // [xsp+70h] [xbp-E0h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a5);
  v11 = objc_retain(a6);
  v12 = v11;
  v32 = v9;
  if ( v9 && v11 )
  {
    v13 = objc_retainAutoreleasedReturnValue((id)sub_1001386A0(a4));
    if ( objc_msgSend(v13, "length") )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", v13));
      v15 = v14;
      if ( v14 )
        v16 = v14;
      else
        v16 = v9;
      objc_msgSend(v12, "setObject:forKeyedSubscript:", v16, v13);
      objc_release(v15);
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "componentsSeparatedByString:", CFSTR(".")));
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "firstObject"));
      objc_release(v17);
      if ( objc_msgSend(v18, "length") )
      {
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", v18));
        v20 = v19;
        if ( v19 )
          v21 = v19;
        else
          v21 = v32;
        objc_msgSend(v12, "setObject:forKeyedSubscript:", v21, v18);
        objc_release(v20);
        v35 = 0u;
        v36 = 0u;
        v33 = 0u;
        v34 = 0u;
        v31 = v10;
        v22 = objc_retain(v10);
        v23 = objc_msgSend(v22, "countByEnumeratingWithState:objects:count:", &v33, v37, 16);
        if ( v23 )
        {
          v24 = v23;
          v25 = *(_QWORD *)v34;
          do
          {
            for ( i = 0; i != v24; i = (char *)i + 1 )
            {
              if ( *(_QWORD *)v34 != v25 )
                objc_enumerationMutation(v22);
              v27 = objc_retainAutoreleasedReturnValue(
                      +[NSString stringWithFormat:](
                        &OBJC_CLASS___NSString,
                        "stringWithFormat:",
                        CFSTR("%@.%@"),
                        v18,
                        *(_QWORD *)(*((_QWORD *)&v33 + 1) + 8LL * (_QWORD)i)));
              v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", v27));
              v29 = v28;
              if ( v28 )
                v30 = v28;
              else
                v30 = v32;
              objc_msgSend(v12, "setObject:forKeyedSubscript:", v30, v27);
              objc_release(v29);
              objc_release(v27);
            }
            v24 = objc_msgSend(v22, "countByEnumeratingWithState:objects:count:", &v33, v37, 16);
          }
          while ( v24 );
        }
        objc_release(v22);
        v10 = v31;
      }
      objc_release(v18);
    }
    objc_release(v13);
  }
  objc_release(v12);
  objc_release(v10);
  objc_release(v32);
}
