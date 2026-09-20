// -[DLWMDNSSocket queryInfosWithData:] @ 0x1001c0870
id __cdecl -[DLWMDNSSocket queryInfosWithData:](DLWMDNSSocket *self, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x21
  char *v5; // x24
  __int64 v6; // x1
  id v7; // x20
  unsigned int v8; // w23
  const u_char *v9; // x24
  const u_char *v10; // x26
  unsigned int v11; // w0
  unsigned __int64 v12; // x22
  NSMutableData *v13; // x25
  __int64 v14; // x1
  void *v15; // x26
  __int64 v16; // x1
  void *v17; // x27
  res_9_ns_rr *v18; // x2
  NSString *v19; // x27
  void *v20; // x27
  void *v21; // x28
  unsigned int id; // [xsp+4h] [xbp-4DCh]
  res_9_ns_msg v24; // [xsp+8h] [xbp-4D8h] BYREF
  res_9_ns_rr v25; // [xsp+58h] [xbp-488h] BYREF

  v3 = objc_retain(a3);
  if ( (sub_1000A2840(objc_msgSend(objc_retainAutorelease(v3), "bytes"), objc_msgSend(v3, "length"), &v24) & 0x80000000) != 0 )
  {
    v7 = objc_retain(__NSArray0__);
  }
  else
  {
    v4 = (char *)objc_msgSend(objc_retainAutorelease(v3), "bytes");
    v5 = (char *)objc_msgSend(v3, "length");
    id = v24._id;
    v7 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
    if ( v24._counts[0] )
    {
      v8 = 0;
      v9 = (const u_char *)&v5[(_QWORD)v4];
      v10 = (const u_char *)(v4 + 12);
      do
      {
        v11 = res_9_dn_skipname(v10, v9);
        if ( (v11 & 0x80000000) != 0 )
          break;
        v12 = (unsigned __int64)&v10[v11 + 4];
        if ( v12 > (unsigned __int64)v9 )
          break;
        if ( !res_9_ns_parserr(&v24, ns_s_qd, v8, &v25) )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", v4, 12));
          -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", v10, v12 - (_QWORD)v10);
          *(_QWORD *)((char *)-[NSMutableData mutableBytes](objc_retainAutorelease(v13), "mutableBytes") + 4) = 256;
          v15 = (void *)objc_opt_new(&OBJC_CLASS___DLWMDNSQueryInfo, v14);
          objc_msgSend(v15, "setQueryId:", id);
          objc_msgSend(v15, "setRrtype:", v25.type);
          objc_msgSend(v15, "setRrclass:", v25.rr_class & 0x7FFF);
          objc_msgSend(v15, "setQueryPacket:", v13);
          v17 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v16);
          objc_msgSend(v15, "setAnswerRecords:", v17);
          objc_release(v17);
          if ( v25.name[0] )
            v18 = &v25;
          else
            v18 = (res_9_ns_rr *)".";
          v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v18));
          objc_msgSend(v15, "setName:", v19);
          objc_release(v19);
          v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "name"));
          v21 = objc_msgSend(v20, "length");
          objc_release(v20);
          if ( v21 )
            objc_msgSend(v7, "addObject:", v15);
          objc_release(v15);
          objc_release(v13);
        }
        ++v8;
        v10 = (const u_char *)v12;
      }
      while ( v8 < v24._counts[0] );
    }
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
