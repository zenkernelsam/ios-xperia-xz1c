// -[DLWTailscaleTunnel identifierForServer:] @ 0x10013c8e0 size=0x28c
id __cdecl -[DLWTailscaleTunnel identifierForServer:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  id v3; // x24
  const __CFString *v4; // x0
  const __CFString *v5; // x8
  const __CFString *v6; // x0
  const __CFString *v7; // x8
  const __CFString *v8; // x0
  __CFString *v9; // x21
  const __CFString *v10; // x8
  const __CFString *v11; // x0
  __CFString *v12; // x22
  const __CFString *v13; // x8
  const __CFString *v14; // x0
  __CFString *v15; // x23
  const __CFString *v16; // x8
  const __CFString *v17; // x0
  __CFString *v18; // x25
  const __CFString *v19; // x8
  const __CFString *v20; // x0
  __CFString *v21; // x26
  const __CFString *v22; // x8
  const __CFString *v23; // x0
  __CFString *v24; // x27
  const __CFString *v25; // x8
  const __CFString *v26; // x0
  __CFString *v27; // x28
  const __CFString *v28; // x8
  const __CFString *v29; // x0
  __CFString *v30; // x19
  const __CFString *v31; // x8
  unsigned int v32; // w20
  const __CFString *v33; // x8
  NSArray *v34; // x20
  NSString *v35; // x19
  id v37; // [xsp+0h] [xbp-C0h]
  __CFString *v38; // [xsp+8h] [xbp-B8h]
  _QWORD v39[11]; // [xsp+10h] [xbp-B0h] BYREF

  if ( !a3 )
    return objc_autoreleaseReturnValue(0);
  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "uuid"));
  if ( v4 )
    v5 = v4;
  else
    v5 = &stru_100735290;
  v38 = (__CFString *)v4;
  v39[0] = v5;
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "host"));
  if ( v6 )
    v7 = v6;
  else
    v7 = &stru_100735290;
  v39[1] = v7;
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "port", v6));
  v9 = (__CFString *)v8;
  if ( v8 )
    v10 = v8;
  else
    v10 = &stru_100735290;
  v39[2] = v10;
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "password"));
  v12 = (__CFString *)v11;
  if ( v11 )
    v13 = v11;
  else
    v13 = &stru_100735290;
  v39[3] = v13;
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "privateKey"));
  v15 = (__CFString *)v14;
  if ( v14 )
    v16 = v14;
  else
    v16 = &stru_100735290;
  v39[4] = v16;
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
  v18 = (__CFString *)v17;
  if ( v17 )
    v19 = v17;
  else
    v19 = &stru_100735290;
  v39[5] = v19;
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "chain"));
  v21 = (__CFString *)v20;
  if ( v20 )
    v22 = v20;
  else
    v22 = &stru_100735290;
  v39[6] = v22;
  v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "dns"));
  v24 = (__CFString *)v23;
  if ( v23 )
    v25 = v23;
  else
    v25 = &stru_100735290;
  v39[7] = v25;
  v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "mtu"));
  v27 = (__CFString *)v26;
  if ( v26 )
    v28 = v26;
  else
    v28 = &stru_100735290;
  v39[8] = v28;
  v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "keepalive"));
  v30 = (__CFString *)v29;
  if ( v29 )
    v31 = v29;
  else
    v31 = &stru_100735290;
  v39[9] = v31;
  v32 = (unsigned int)objc_msgSend(v3, "ota");
  objc_release(v3);
  v33 = CFSTR("0");
  if ( v32 )
    v33 = CFSTR("1");
  v39[10] = v33;
  v34 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v39, 11));
  objc_release(v30);
  objc_release(v27);
  objc_release(v24);
  objc_release(v21);
  objc_release(v18);
  objc_release(v15);
  objc_release(v12);
  objc_release(v9);
  objc_release(v37);
  objc_release(v38);
  v35 = objc_retainAutoreleasedReturnValue(-[NSArray componentsJoinedByString:](v34, "componentsJoinedByString:", CFSTR("|")));
  objc_release(v34);
  return objc_autoreleaseReturnValue(v35);
}