// -[DLWLogicalRule matchWithMeta:block:] @ 0x100174a28
void __cdecl -[DLWLogicalRule matchWithMeta:block:](DLWLogicalRule *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, __int64); // x20
  DLWScriptItem *v8; // x22
  __int64 v9; // x1
  void *v10; // x22
  void *v11; // x22
  void *v12; // x23
  void *v13; // x23
  void *v14; // x24
  void *v15; // x23
  void *v16; // x23
  void *v17; // x23
  DLWScriptItem *v18; // x21
  void *v19; // x23
  id v20; // x0
  void (__fastcall *v21)(id, __int64); // x8
  void (__fastcall **v22)(id, __int64); // x0
  __int64 v23; // x1
  _QWORD v24[4]; // [xsp+0h] [xbp-60h] BYREF
  id v25; // [xsp+20h] [xbp-40h]
  char v26; // [xsp+2Fh] [xbp-31h] BYREF

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(id, __int64))objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script"));
  objc_release(v8);
  if ( !v8 )
  {
    v26 = 0;
    if ( -[DLWLogicalRule matchWithMeta:resolved:](self, "matchWithMeta:resolved:", v6, &v26) )
    {
      v7[2](v7, 2);
      goto LABEL_17;
    }
    v21 = v7[2];
    if ( v26 != 1 )
    {
      v22 = v7;
      v23 = 0;
LABEL_16:
      v21(v22, v23);
      goto LABEL_17;
    }
LABEL_15:
    v22 = v7;
    v23 = 1;
    goto LABEL_16;
  }
  if ( -[DLWLogicalRule requiresResolve](self, "requiresResolve") )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "destIP"));
    objc_release(v10);
    if ( !v10 )
    {
      v21 = v7[2];
      goto LABEL_15;
    }
  }
  v11 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleMessage, v9);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "url"));
  objc_msgSend(v11, "setUrl:", v12);
  objc_release(v12);
  objc_msgSend(v11, "setDestPort:", objc_msgSend(v6, "port"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "domain"));
  if ( v13 )
  {
    objc_msgSend(v11, "setHostname:", v13);
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
    objc_msgSend(v11, "setHostname:", v14);
    objc_release(v14);
  }
  objc_release(v13);
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "userAgent"));
  objc_msgSend(v11, "setUserAgent:", v15);
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "destIP"));
  objc_release(v16);
  if ( v16 )
  {
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "destIP"));
    objc_msgSend(v11, "setDnsResult:", v17);
    objc_release(v17);
    objc_msgSend(v11, "setResolved:", 1);
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script"));
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "queue"));
  v24[0] = _NSConcreteStackBlock;
  v24[1] = 3254779904LL;
  v24[2] = sub_100174CDC;
  v24[3] = &unk_10071CEF0;
  v25 = objc_retain(v7);
  v20 = objc_unsafeClaimAutoreleasedReturnValue(-[DLWScriptItem evaluateWithQueue:request:done:](v18, "evaluateWithQueue:request:done:", v19, v11, v24));
  objc_release(v19);
  objc_release(v18);
  objc_release(v25);
  objc_release(v11);
LABEL_17:
  objc_release(v7);
  objc_release(v6);
}
