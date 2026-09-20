// -[DLWLowSocket sessionWithDelegate:address:] @ 0x100024d08 size=0x208
id __cdecl -[DLWLowSocket sessionWithDelegate:address:](DLWLowSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x22
  unsigned int v8; // w0
  unsigned int v9; // w24
  __int64 v10; // x21
  __int64 v11; // x1
  void *v12; // x21
  DLWServer *v13; // x23
  int v14; // w8
  unsigned __int16 *v15; // x0
  unsigned __int64 v16; // x9
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x22
  char *v19; // x0
  NSMutableDictionary *v20; // x20
  NSNumber *v21; // x22

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = -[DLWLowSocket nextLocalPort](self, "nextLocalPort");
  v9 = v8 + 1;
  v10 = (unsigned __int16)(v8 + 1);
  -[DLWLowSocket setNextLocalPort:](self, "setNextLocalPort:", v10);
  if ( (unsigned int)v10 <= 1 )
  {
    v9 = 2;
    -[DLWLowSocket setNextLocalPort:](self, "setNextLocalPort:", 2);
  }
  v12 = (void *)objc_opt_new(&OBJC_CLASS___DLWUDPTunnelSession, v11);
  objc_msgSend(v12, "setLocalPort:", (unsigned __int16)v9);
  objc_msgSend(v12, "setAddress:", v6);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  objc_msgSend(v12, "setServer:", v13);
  objc_release(v13);
  objc_msgSend(v12, "setDelegate:", v7);
  objc_release(v7);
  v14 = *((unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + 1);
  if ( v14 == 30 )
  {
    v19 = (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
    v18 = sub_100023F40(v19 + 8, *((unsigned __int16 *)v19 + 1), bswap32(v9) >> 16);
  }
  else if ( v14 == 2 )
  {
    v15 = (unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
    v16 = 0xC6A4A7935BD1E995LL * (bswap32(v9) & 0xFFFF0000 | (unsigned __int64)v15[1]);
    v17 = 0xC6A4A7935BD1E995LL
        * ((0xC6A4A7935BD1E995LL * (v16 ^ (v16 >> 47)))
         ^ (0xC6A4A7935BD1E995LL
          * ((0xC6A4A7935BD1E995LL
            * ((0xC6A4A7935BD1E995LL * *((unsigned int *)v15 + 1))
             ^ ((0xC6A4A7935BD1E995LL * *((unsigned int *)v15 + 1)) >> 47)))
           ^ 0xB160EA8090F805BALL)));
    v18 = (0xC6A4A7935BD1E995LL * (v17 ^ (v17 >> 47))) ^ ((0xC6A4A7935BD1E995LL * (v17 ^ (v17 >> 47))) >> 47);
  }
  else
  {
    v18 = 0;
  }
  objc_msgSend(v12, "setSessionId:", v18);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket smap](self, "smap"));
  v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v18));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v20, "setObject:forKeyedSubscript:", v12, v21);
  objc_release(v21);
  objc_release(v20);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}