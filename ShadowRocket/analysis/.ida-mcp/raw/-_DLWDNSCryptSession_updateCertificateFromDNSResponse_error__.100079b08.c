// -[DLWDNSCryptSession updateCertificateFromDNSResponse:error:] @ 0x100079b08 size=0x308
bool __cdecl -[DLWDNSCryptSession updateCertificateFromDNSResponse:error:](
        DLWDNSCryptSession *self,
        SEL a2,
        id a3,
        id *a4)
{
  int v4; // w23
  id v6; // x19
  __CFString *v7; // x2
  int v8; // w27
  int v9; // w22
  const u_char *rdata; // x26
  unsigned __int64 rdlength; // x24
  NSMutableData *v12; // x23
  __int64 v13; // x8
  __int64 v14; // x20
  unsigned __int64 v15; // x25
  unsigned int v16; // w20
  int v17; // w0
  int v18; // w1
  bool v19; // w20
  int v21; // w20
  __int128 v22; // q1
  int v23; // [xsp+8h] [xbp-548h]
  res_9_ns_msg v24; // [xsp+10h] [xbp-540h] BYREF
  __int128 v25; // [xsp+60h] [xbp-4F0h] BYREF
  __int128 v26; // [xsp+70h] [xbp-4E0h]
  __int128 v27; // [xsp+80h] [xbp-4D0h]
  __int64 v28; // [xsp+90h] [xbp-4C0h]
  res_9_ns_rr v29; // [xsp+98h] [xbp-4B8h] BYREF
  _BYTE v30[56]; // [xsp+4B0h] [xbp-A0h] BYREF

  v4 = (int)a4;
  v6 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v6, "length") <= 0xB )
  {
    v7 = CFSTR("DNSCrypt certificate response is too short");
LABEL_29:
    v17 = v4;
    v18 = 2;
    goto LABEL_30;
  }
  if ( res_9_ns_initparse(
         (const u_char *)objc_msgSend(objc_retainAutorelease(v6), "bytes"),
         (int)objc_msgSend(v6, "length"),
         &v24) < 0 )
  {
    v7 = CFSTR("Invalid DNSCrypt certificate DNS response");
    goto LABEL_29;
  }
  memset(v30, 0, sizeof(v30));
  v8 = v24._counts[1];
  if ( v24._counts[1] )
  {
    v23 = v4;
    v9 = 0;
    do
    {
      if ( (res_9_ns_parserr(&v24, ns_s_an, v9, &v29) & 0x80000000) == 0 && v29.type == 16 )
      {
        rdata = v29.rdata;
        rdlength = v29.rdlength;
        v12 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v29.rdlength));
        if ( rdlength )
        {
          v13 = 0;
          while ( 1 )
          {
            v14 = v13 + 1;
            v15 = rdata[v13];
            if ( rdlength - (v13 + 1) < v15 )
              break;
            -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", &rdata[v14], v15);
            v13 = v14 + v15;
            if ( v14 + v15 >= rdlength )
              goto LABEL_12;
          }
        }
        else
        {
LABEL_12:
          v28 = 0;
          v26 = 0u;
          v27 = 0u;
          v25 = 0u;
          if ( -[DLWDNSCryptSession parseCertificate:candidate:](self, "parseCertificate:candidate:", v12, &v25) )
          {
            if ( v30[0] != 1
              || DWORD1(v25) > *(_DWORD *)&v30[4]
              || DWORD1(v25) == *(_DWORD *)&v30[4] && WORD1(v25) > (unsigned int)*(unsigned __int16 *)&v30[2] )
            {
              sodium_memzero(v30, 0x38u);
              *(_OWORD *)v30 = v25;
              *(_OWORD *)&v30[16] = v26;
              *(_OWORD *)&v30[32] = v27;
              *(_QWORD *)&v30[48] = v28;
            }
            sodium_memzero(&v25, 0x38u);
          }
        }
        objc_release(v12);
      }
      ++v9;
    }
    while ( v9 != v8 );
    v4 = v23;
    if ( (v30[0] & 1) != 0 )
    {
      if ( !-[DLWDNSCryptSession isReady](self, "isReady")
        || (v16 = *(_DWORD *)&v30[4], v16 >= -[DLWDNSCryptSession certificateSerial](self, "certificateSerial"))
        && ((v21 = *(_DWORD *)&v30[4], v21 != -[DLWDNSCryptSession certificateSerial](self, "certificateSerial"))
         || *(unsigned __int16 *)&v30[2] >= (unsigned int)self->_construction) )
      {
        v22 = *(_OWORD *)&v30[40];
        *(_OWORD *)self->_sharedKey = *(_OWORD *)&v30[24];
        *(_OWORD *)&self->_sharedKey[16] = v22;
        *(_QWORD *)self->_clientMagic = *(_QWORD *)&v30[16];
        self->_construction = *(_WORD *)&v30[2];
        -[DLWDNSCryptSession setCertificateSerial:](self, "setCertificateSerial:", *(unsigned int *)&v30[4]);
        -[DLWDNSCryptSession setCertificateNotBefore:](self, "setCertificateNotBefore:", *(unsigned int *)&v30[8]);
        -[DLWDNSCryptSession setCertificateNotAfter:](self, "setCertificateNotAfter:", *(unsigned int *)&v30[12]);
        v19 = 1;
        -[DLWDNSCryptSession setReady:](self, "setReady:", 1);
        sodium_memzero(v30, 0x38u);
        goto LABEL_31;
      }
      sodium_memzero(v30, 0x38u);
      v7 = CFSTR("DNSCrypt certificate rollback rejected");
      goto LABEL_29;
    }
  }
  v7 = CFSTR("No usable DNSCrypt certificate");
  v17 = v4;
  v18 = 3;
LABEL_30:
  sub_1000796BC(v17, v18, v7);
  v19 = 0;
LABEL_31:
  objc_release(v6);
  return v19;
}