// +[DLWMkcpObfs obfsWithName:config:] @ 0x10044f044
DLWMkcpObfs *__cdecl +[DLWMkcpObfs obfsWithName:config:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  __objc2_class *v7; // x0
  DLWMkcpObfsDNS *v8; // x21
  const __CFString *v10; // x0
  __CFString *v11; // x22
  const __CFString *v12; // x2

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("wechat-video")) )
  {
    v7 = &OBJC_CLASS___DLWMkcpObfsWechat;
LABEL_11:
    v8 = -[__objc2_class new](v7, "new");
    goto LABEL_12;
  }
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("srtp")) )
  {
    v7 = &OBJC_CLASS___DLWMkcpObfsSRTP;
    goto LABEL_11;
  }
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("dtls")) )
  {
    v7 = &OBJC_CLASS___DLWMkcpObfsDTLS;
    goto LABEL_11;
  }
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("wireguard")) )
  {
    v7 = &OBJC_CLASS___DLWMkcpObfsWireguard;
    goto LABEL_11;
  }
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("utp")) )
  {
    v7 = &OBJC_CLASS___DLWMkcpObfsUTP;
    goto LABEL_11;
  }
  if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("dns")) )
  {
    v8 = +[DLWMkcpObfsDNS new](&OBJC_CLASS___DLWMkcpObfsDNS, "new");
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("domain")));
    v11 = (__CFString *)v10;
    if ( v10 )
      v12 = v10;
    else
      v12 = &stru_100735290;
    -[DLWMkcpObfsDNS setDomain:](v8, "setDomain:", v12);
    objc_release(v11);
  }
  else
  {
    v8 = 0;
  }
LABEL_12:
  objc_release(v6);
  objc_release(v5);
  return (DLWMkcpObfs *)objc_autoreleaseReturnValue(v8);
}
