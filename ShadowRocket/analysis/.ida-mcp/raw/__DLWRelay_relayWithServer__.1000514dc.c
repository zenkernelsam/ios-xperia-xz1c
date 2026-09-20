// +[DLWRelay relayWithServer:] @ 0x1000514dc
id __cdecl +[DLWRelay relayWithServer:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  void *v5; // x20
  void *v6; // x21
  unsigned __int8 v7; // w22
  __objc2_class **v8; // x8
  void *v9; // x20
  void *v10; // x0
  void *v11; // x21
  DLWChainRelay *v12; // x22
  DLWRelay *v13; // x23
  void *v14; // x20
  unsigned int v15; // w21

  v3 = objc_retain(a3);
  if ( !v3 )
    goto LABEL_14;
  v4 = objc_opt_class(&OBJC_CLASS___DLWServer);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) == 0 )
    goto LABEL_14;
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "type"));
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("Shadowsocks")) )
  {
    objc_release(v5);
LABEL_6:
    v8 = &classRef_DLWSSRelay;
    goto LABEL_7;
  }
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "type"));
  v7 = (unsigned __int8)objc_msgSend(v6, "isEqualToString:", CFSTR("Brook"));
  objc_release(v6);
  objc_release(v5);
  if ( (v7 & 1) != 0 )
    goto LABEL_6;
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "type"));
  v15 = (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("ShadowsocksR"));
  objc_release(v14);
  if ( !v15 )
  {
LABEL_14:
    v12 = 0;
    goto LABEL_15;
  }
  v8 = &classRef_DLWSSRRelay;
LABEL_7:
  v9 = objc_msgSend(objc_alloc(*v8), "initWithServer:", v3);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "forward"));
  v11 = v10;
  if ( v10 && ((unsigned int)objc_msgSend(v10, "supportsOverUdp") & 1) != 0 )
  {
    v12 = -[DLWRelay initWithServer:](objc_alloc(&OBJC_CLASS___DLWChainRelay), "initWithServer:", v3);
    -[DLWChainRelay setRelay:](v12, "setRelay:", v9);
    v13 = objc_retainAutoreleasedReturnValue(+[DLWRelay relayWithServer:](&OBJC_CLASS___DLWRelay, "relayWithServer:", v11));
    -[DLWChainRelay setForward:](v12, "setForward:", v13);
    objc_release(v13);
  }
  else
  {
    v12 = objc_retain(v9);
  }
  objc_release(v11);
  objc_release(v9);
LABEL_15:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v12);
}
