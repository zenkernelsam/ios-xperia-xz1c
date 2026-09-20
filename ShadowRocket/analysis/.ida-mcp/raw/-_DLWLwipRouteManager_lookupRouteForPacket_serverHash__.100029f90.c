// -[DLWLwipRouteManager lookupRouteForPacket:serverHash:] @ 0x100029f90
id __cdecl -[DLWLwipRouteManager lookupRouteForPacket:serverHash:](
        DLWLwipRouteManager *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v7; // x0
  char *v8; // x0
  in_addr *v9; // x21
  NSData *v10; // x19
  _DWORD *v11; // x0
  in_addr_t *v12; // x20
  in_addr_t *v13; // x0
  in_addr_t v14; // w8
  DLWLogger *v15; // x22
  in_addr v16; // w22
  DLWLogger *v17; // x21
  __int128 v19; // [xsp+10h] [xbp-40h] BYREF
  unsigned __int64 v20; // [xsp+20h] [xbp-30h]

  v7 = objc_retainAutorelease(a3);
  v8 = (char *)objc_msgSend(a3, "mutableBytes");
  v9 = (in_addr *)v8;
  if ( (*v8 & 0xF0) == 0x40 )
  {
    LODWORD(v19) = *((_DWORD *)v8 + 3);
    *(_QWORD *)((char *)&v19 + 4) = a4;
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              &v19,
              12,
              0));
    v11 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->rawMap, v10));
    v12 = v11;
    if ( v11 )
    {
      ++*((_QWORD *)v11 + 1);
      v9[3].s_addr = v11[4];
    }
    else if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v15, "log:format:", 1, CFSTR("lwip route ipv4 source not found => %s"), inet_ntoa(v9[3]));
      objc_release(v15);
    }
  }
  else
  {
    v19 = *(_OWORD *)(v8 + 8);
    v20 = a4;
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              &v19,
              24,
              0));
    v13 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->rawMap, v10));
    v12 = v13;
    if ( v13 )
    {
      ++*((_QWORD *)v13 + 1);
      v14 = v13[4];
      qmemcpy(&v9[2], "Shadowrocket", 12);
      v9[5].s_addr = v14;
    }
    else if ( byte_100804E10 == 1 )
    {
      v16.s_addr = v9[5].s_addr;
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v17, "log:format:", 1, CFSTR("lwip route ipv6 source not found => %s"), inet_ntoa(v16));
      objc_release(v17);
    }
  }
  objc_release(v10);
  return objc_autoreleaseReturnValue(v12);
}
