// -[DLWLowSocket sendDNSQuery:address:type:] @ 0x100027e10 size=0x334
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWLowSocket sendDNSQuery:address:type:](DLWLowSocket *self, SEL a2, id a3, id a4, unsigned __int8 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x21
  DLWLogger *v10; // x23
  NSString *v11; // x24
  void *v12; // x25
  void *v13; // x24
  void *v14; // x23
  const char *v15; // x26
  __int64 v16; // x22
  size_t v17; // x22
  unsigned int v18; // w23
  _WORD *v19; // x25
  unsigned int *v20; // x0
  __int64 v21; // x9
  int v22; // w8
  char *v23; // x27
  char *v24; // x28
  int v25; // w9
  unsigned int addr; // w9
  unsigned int v27; // w10
  unsigned int v28; // w0
  char v29; // w9
  char *i; // x8
  int v31; // w10
  NSData *v32; // x22
  __int16 v33; // [xsp+18h] [xbp-58h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
    -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("lwip <%@> send query => %@ type => %u"), v11, v12, v5);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
  }
  v33 = v5;
  v13 = objc_msgSend(v9, "length");
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
  v15 = (const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String");
  objc_release(v14);
  if ( v13 == (void *)4 )
    v16 = 40;
  else
    v16 = 60;
  v17 = strlen(v15) + v16;
  v18 = v17 + 6;
  v19 = calloc(1u, v17 + 6);
  v20 = (unsigned int *)objc_msgSend(objc_retainAutorelease(v9), "bytes");
  v21 = 10;
  if ( v13 == (void *)4 )
    v22 = 20;
  else
    v22 = 40;
  if ( v13 != (void *)4 )
    v21 = 20;
  v23 = (char *)&v19[v21];
  v24 = (char *)&v19[v21 + 10];
  if ( v13 == (void *)4 )
  {
    *(_BYTE *)v19 = 69;
    v25 = self->ip_id + 1;
    self->ip_id = v25;
    v19[2] = bswap32(v25) >> 16;
    v19[4] = 4607;
    v19[1] = bswap32(v18) >> 16;
    v27 = *v20;
    addr = self->server_ip.addr;
  }
  else
  {
    *((_BYTE *)v19 + 7) = BYTE1(v18);
    *((_BYTE *)v19 + 6) = 17;
    *((_DWORD *)v19 + 6) = *v20;
    *((_DWORD *)v19 + 7) = v20[1];
    *((_DWORD *)v19 + 8) = v20[2];
    *((_DWORD *)v19 + 9) = v20[3];
    addr = self->server_ip6.addr[1];
    *((_DWORD *)v19 + 2) = self->server_ip6.addr[0];
    v27 = self->server_ip6.addr[2];
    *((_DWORD *)v19 + 5) = self->server_ip6.addr[3];
    *(_DWORD *)v19 = 61551;
    v19[2] = bswap32(v17 - 34) >> 16;
  }
  *((_DWORD *)v19 + 3) = addr;
  *((_DWORD *)v19 + 4) = v27;
  *((_WORD *)v23 + 2) = bswap32(v18 - v22) >> 16;
  *(_DWORD *)v23 = 889192704;
  v28 = (unsigned int)objc_msgSend(v8, "queryId");
  v29 = 0;
  *((_WORD *)v23 + 4) = __rev16(v28);
  v23[10] = 1;
  *((_WORD *)v23 + 6) = 256;
  for ( i = v23 + 21; ; ++i )
  {
    v31 = *(unsigned __int8 *)v15;
    if ( v31 != 46 )
      break;
    *v24 = v29;
    v29 = 0;
    v24 = i;
LABEL_19:
    ++v15;
  }
  if ( *v15 )
  {
    *i = v31;
    ++v29;
    goto LABEL_19;
  }
  if ( v29 )
    *v24 = v29;
  *i = 0;
  *(_WORD *)(i + 1) = v33 << 8;
  *(_WORD *)(i + 3) = 256;
  *((_WORD *)v23 + 3) = 0;
  if ( v13 == (void *)4 )
  {
    *((_WORD *)v23 + 3) = sub_100021108(v19);
    v19[5] = 0;
    v19[5] = sub_1000210C0(v19, *(_BYTE *)v19 & 0xF);
  }
  else
  {
    *((_WORD *)v23 + 3) = sub_100021188(v19);
  }
  v32 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v19,
            v17 + 6,
            1));
  -[DLWLowSocket sendRawPacket:](self, "sendRawPacket:", v32);
  objc_release(v32);
  objc_release(v9);
  objc_release(v8);
}