// -[DLWEDNSClientSubnet dataByApplyingToDNSMessage:type:] @ 0x1001bf5b8
id __cdecl -[DLWEDNSClientSubnet dataByApplyingToDNSMessage:type:](
        DLWEDNSClientSubnet *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  int type; // w23
  id v6; // x19
  const u_char *v7; // x21
  res_9_ns_rr *v8; // x20
  size_t v9; // x0
  unsigned __int64 v10; // x9
  NSData *v11; // x20
  unsigned __int8 v12; // w24
  int v13; // w25
  NSMutableData *v14; // x21
  unsigned __int8 v15; // w0
  __int16 v16; // w8
  char *v17; // x0
  char *v18; // x24
  char *v19; // x23
  int v20; // w27
  int v21; // w25
  unsigned int rdlength; // w28
  char v23; // w26
  __int64 v25; // x26
  unsigned __int64 v26; // x9
  __int64 v27; // x24
  __int64 v28; // x23
  unsigned __int64 v29; // x27
  __int64 v30; // x25
  unsigned __int64 v31; // x10
  __int64 v32; // x12
  unsigned __int64 v33; // x13
  char *v34; // x22
  signed __int64 v35; // x24
  signed __int64 v36; // x28
  char *v38; // x0
  unsigned __int64 v39; // x9
  __int64 v40; // x8
  unsigned __int64 v41; // x3
  NSMutableData *v42; // x21
  unsigned __int64 i; // x22
  __int64 v44; // x25
  NSMutableData *v45; // x23
  char *v46; // [xsp+0h] [xbp-500h]
  unsigned __int64 v47; // [xsp+0h] [xbp-500h]
  const u_char *rdata; // [xsp+8h] [xbp-4F8h]
  unsigned int v49; // [xsp+12h] [xbp-4EEh] BYREF
  __int16 v50; // [xsp+16h] [xbp-4EAh]
  __int16 v51; // [xsp+1Ah] [xbp-4E6h] BYREF
  __int16 v52; // [xsp+1Ch] [xbp-4E4h] BYREF
  char v53; // [xsp+1Fh] [xbp-4E1h] BYREF
  res_9_ns_msg v54; // [xsp+20h] [xbp-4E0h] BYREF
  _WORD v55[3]; // [xsp+70h] [xbp-490h] BYREF
  unsigned __int8 v56; // [xsp+76h] [xbp-48Ah]
  char v57; // [xsp+77h] [xbp-489h]
  __int64 v58; // [xsp+78h] [xbp-488h] BYREF
  res_9_ns_rr v59; // [xsp+88h] [xbp-478h] BYREF

  type = a4;
  v6 = objc_retain(a3);
  v7 = (const u_char *)objc_msgSend(objc_retainAutorelease(v6), "bytes");
  if ( res_9_ns_initparse(v7, (int)objc_msgSend(v6, "length"), &v54) < 0 )
    goto LABEL_69;
  if ( type != 255 )
  {
    if ( type == 28 )
      goto LABEL_19;
    if ( type != 12 )
      goto LABEL_22;
  }
  if ( !v54._counts[0]
    || res_9_ns_parserr(&v54, ns_s_qd, 0, &v59) < 0
    || type == 255 && (type = v59.type, !-[DLWEDNSClientSubnet supportsType:](self, "supportsType:", v59.type)) )
  {
LABEL_69:
    v14 = (NSMutableData *)objc_retain(v6);
    goto LABEL_70;
  }
  if ( type == 28 )
    goto LABEL_19;
  if ( type == 12 )
  {
    if ( v59.name[0] )
      v8 = &v59;
    else
      v8 = (res_9_ns_rr *)".";
    v9 = strlen(v8->name);
    if ( v9 && (v10 = v9 - (v8->name[v9 - 1] == 46), v10 >= 8) && (v10 == 8 || v8->name[v10 - 9] == 46) )
    {
      type = 12;
      if ( !strncasecmp(&v8->name[v10 - 8], "ip6.arpa", 8u) )
      {
LABEL_19:
        v11 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address6](self, "address6"));
        v12 = -[DLWEDNSClientSubnet prefix6](self, "prefix6");
        v13 = 1;
        if ( v11 )
          goto LABEL_23;
        goto LABEL_25;
      }
    }
    else
    {
      type = 12;
    }
  }
LABEL_22:
  v11 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address](self, "address"));
  v12 = -[DLWEDNSClientSubnet prefix](self, "prefix");
  v13 = 0;
  if ( v11 )
    goto LABEL_23;
LABEL_25:
  if ( type == 1 || type == 28 )
    goto LABEL_69;
  if ( v13 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address](self, "address"));
    v15 = -[DLWEDNSClientSubnet prefix](self, "prefix");
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWEDNSClientSubnet address6](self, "address6"));
    v15 = -[DLWEDNSClientSubnet prefix6](self, "prefix6");
  }
  v12 = v15;
  if ( !v11 )
    goto LABEL_69;
  v13 ^= 1u;
LABEL_23:
  if ( -[NSData length](v11, "length") < 0x11 )
  {
    v55[0] = 2048;
    v55[1] = bswap32((unsigned int)-[NSData length](v11, "length") + 4) >> 16;
    if ( v13 )
      v16 = 512;
    else
      v16 = 256;
    v55[2] = v16;
    v56 = v12;
    v57 = 0;
    __memcpy_chk(&v58, -[NSData bytes](objc_retainAutorelease(v11), "bytes"), -[NSData length](v11, "length"), 16);
    v17 = -[NSData length](v11, "length");
    v18 = v17;
    v19 = v17 + 8;
    v20 = v54._counts[3];
    if ( !v54._counts[3] )
    {
LABEL_64:
      v53 = 0;
      v52 = 10496;
      v51 = -12284;
      v50 = 0;
      v49 = bswap32((unsigned int)v19) >> 16;
      v14 = objc_retainAutoreleasedReturnValue(
              +[NSMutableData dataWithCapacity:](
                &OBJC_CLASS___NSMutableData,
                "dataWithCapacity:",
                (char *)objc_msgSend(v6, "length", v46) + (_QWORD)v18 + 19));
      -[NSMutableData appendData:](v14, "appendData:", v6);
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", &v53, 1);
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", &v52, 2);
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", &v51, 2);
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", (char *)&v49 + 2, 4);
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", &v49, 2);
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", v55, v19);
      *((_WORD *)-[NSMutableData mutableBytes](objc_retainAutorelease(v14), "mutableBytes") + 5) = bswap32(v20 + 1) >> 16;
      goto LABEL_65;
    }
    v46 = v17 + 8;
    rdata = 0;
    v21 = 0;
    rdlength = 0;
    v23 = 0;
    while ( (res_9_ns_parserr(&v54, ns_s_ar, v21, &v59) & 0x80000000) == 0 )
    {
      if ( v59.type == 41 )
      {
        if ( (v23 & 1) != 0 )
          break;
        rdata = v59.rdata;
        rdlength = v59.rdlength;
        v23 = 1;
      }
      else if ( v59.type == 250 || v59.type == 24 )
      {
        break;
      }
      if ( v20 == ++v21 )
      {
        v19 = v46;
        if ( (v23 & 1) == 0 )
          goto LABEL_64;
        v25 = rdlength;
        if ( rdlength )
        {
          v26 = 0;
          v27 = 0;
          v28 = 0;
          v29 = 0;
          v30 = 0x7FFFFFFFFFFFFFFFLL;
          while ( rdlength - v26 > 3 )
          {
            v31 = (bswap32(*(unsigned __int16 *)&rdata[v26 + 2]) >> 16) + 4LL;
            if ( v31 > rdlength - v26 )
              break;
            if ( v30 == 0x7FFFFFFFFFFFFFFFLL )
              v32 = v26;
            else
              v32 = v30;
            if ( v30 == 0x7FFFFFFFFFFFFFFFLL )
              v33 = v31;
            else
              v33 = v29;
            if ( *(_WORD *)&rdata[v26] == 2048 )
            {
              v30 = v32;
              v29 = v33;
              ++v28;
              v27 += v31;
            }
            v26 += v31;
            if ( v26 >= rdlength )
            {
              if ( !v28 )
              {
                v19 = v46;
                goto LABEL_72;
              }
              if ( -[DLWEDNSClientSubnet forced](self, "forced") )
              {
                v34 = &v46[rdlength - v27];
                if ( !((unsigned __int64)v34 >> 16) )
                {
                  v35 = rdata - v7;
                  if ( v28 == 1 )
                  {
                    v36 = rdata - v7;
                    goto LABEL_74;
                  }
                  v42 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v34));
                  for ( i = 0; i < rdlength; i += v44 )
                  {
                    v44 = (bswap32(*(unsigned __int16 *)&rdata[i + 2]) >> 16) + 4LL;
                    if ( *(_WORD *)&rdata[i] != 2048 )
                      -[NSMutableData appendBytes:length:](v42, "appendBytes:length:");
                  }
                  -[NSMutableData appendBytes:length:](v42, "appendBytes:length:", v55, v46, v46);
                  v45 = v42;
                  v14 = objc_retainAutoreleasedReturnValue(
                          +[NSMutableData dataWithCapacity:](
                            &OBJC_CLASS___NSMutableData,
                            "dataWithCapacity:",
                            (char *)objc_msgSend(v6, "length") + -[NSMutableData length](v42, "length") - rdlength));
                  -[NSMutableData appendData:](v14, "appendData:", v6);
                  v36 = v35;
                  -[NSMutableData replaceBytesInRange:withBytes:length:](
                    v14,
                    "replaceBytesInRange:withBytes:length:",
                    v35,
                    v25,
                    -[NSMutableData bytes](objc_retainAutorelease(v45), "bytes"),
                    -[NSMutableData length](v45, "length"));
                  LODWORD(v34) = (unsigned int)-[NSMutableData length](v45, "length");
                  objc_release(v45);
                  goto LABEL_84;
                }
              }
              goto LABEL_24;
            }
          }
          break;
        }
        v27 = 0;
        v29 = 0;
        v30 = 0x7FFFFFFFFFFFFFFFLL;
LABEL_72:
        v34 = &v19[rdlength - v27];
        if ( (unsigned __int64)v34 >> 16 )
          break;
        LODWORD(v28) = 0;
        v36 = rdata - v7;
LABEL_74:
        v38 = (char *)objc_msgSend(v6, "length", v46);
        if ( v47 >= v29 )
          v39 = v47 - v29;
        else
          v39 = 0;
        v14 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", &v38[v39]));
        -[NSMutableData appendData:](v14, "appendData:", v6);
        if ( (_DWORD)v28 )
          v40 = v30;
        else
          v40 = v25;
        if ( (_DWORD)v28 )
          v41 = v29;
        else
          v41 = 0;
        -[NSMutableData replaceBytesInRange:withBytes:length:](
          v14,
          "replaceBytesInRange:withBytes:length:",
          v36 + v40,
          v41,
          v55,
          v47);
LABEL_84:
        HIWORD(v49) = bswap32((unsigned int)v34) >> 16;
        -[NSMutableData replaceBytesInRange:withBytes:](
          v14,
          "replaceBytesInRange:withBytes:",
          v36 - 2,
          2,
          (char *)&v49 + 2);
        goto LABEL_65;
      }
    }
  }
LABEL_24:
  v14 = (NSMutableData *)objc_retain(v6);
LABEL_65:
  objc_release(v11);
LABEL_70:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v14);
}
