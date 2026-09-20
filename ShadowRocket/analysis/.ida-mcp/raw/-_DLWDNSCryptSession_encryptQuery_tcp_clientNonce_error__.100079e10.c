// -[DLWDNSCryptSession encryptQuery:tcp:clientNonce:error:] @ 0x100079e10 size=0x350
id __cdecl -[DLWDNSCryptSession encryptQuery:tcp:clientNonce:error:](
        DLWDNSCryptSession *self,
        SEL a2,
        id a3,
        bool a4,
        id *a5,
        id *a6)
{
  int v6; // w20
  _BOOL4 v8; // w23
  id v10; // x19
  time_t v11; // x24
  __CFString *v12; // x2
  int v13; // w0
  int v14; // w1
  NSMutableData *v15; // x20
  void *v17; // x0
  unsigned __int64 v18; // x8
  void *v19; // x0
  unsigned __int64 v20; // x23
  unsigned __int64 v21; // x8
  unsigned __int64 v22; // x25
  unsigned __int64 minimumUDPPacketLength; // x8
  NSMutableData *v24; // x23
  void *v25; // x24
  NSData *v26; // x24
  NSMutableData *v27; // x25
  char *v28; // x26
  __int128 v29; // q0
  int construction; // w28
  void *v31; // x27
  NSUInteger v32; // x2
  __int64 v33; // x5
  __int64 v34; // x6
  __int64 v35; // x7
  __int64 v36; // x0
  unsigned __int8 *sharedKey; // x4
  int v38; // w0
  int v39; // w22
  NSData *v40; // x0
  __int64 v41; // [xsp+0h] [xbp-70h] BYREF
  __int64 v42; // [xsp+8h] [xbp-68h]
  __int64 v43; // [xsp+10h] [xbp-60h]

  v6 = (int)a6;
  v8 = a4;
  v10 = objc_retain(a3);
  v11 = time(0);
  if ( !-[DLWDNSCryptSession isReady](self, "isReady")
    || v11 < -[DLWDNSCryptSession certificateNotBefore](self, "certificateNotBefore")
    || v11 >= (unsigned __int64)-[DLWDNSCryptSession certificateNotAfter](self, "certificateNotAfter") )
  {
    v12 = CFSTR("DNSCrypt certificate is not ready or has expired");
    v13 = v6;
    v14 = 4;
    goto LABEL_7;
  }
  if ( (unsigned __int64)objc_msgSend(v10, "length") <= 0xB )
  {
    v12 = CFSTR("DNS query is too short");
    v13 = v6;
    v14 = 6;
LABEL_7:
    sub_1000796BC(v13, v14, v12);
    v15 = 0;
    goto LABEL_8;
  }
  v17 = objc_msgSend(v10, "length");
  v18 = 1147;
  if ( v8 )
    v18 = 4027;
  if ( (unsigned __int64)v17 > v18 )
  {
    if ( v8 )
      v12 = CFSTR("DNSCrypt TCP query is too large");
    else
      v12 = CFSTR("DNSCrypt UDP query requires TCP");
    goto LABEL_15;
  }
  v19 = objc_msgSend(v10, "length");
  if ( v8 )
  {
    v20 = ((unsigned __int64)v19 + 132) & 0xFFFFFFFFFFFFFFC0LL;
    v21 = (4096 - v20) >> 6;
    if ( v21 >= 3 )
      LODWORD(v21) = 3;
    v22 = v20 + ((unsigned int)randombytes_uniform((unsigned int)(v21 + 1)) << 6);
  }
  else
  {
    minimumUDPPacketLength = (unsigned __int64)v19 + 69;
    if ( (unsigned __int64)v19 + 69 <= self->_minimumUDPPacketLength )
      minimumUDPPacketLength = self->_minimumUDPPacketLength;
    v22 = (minimumUDPPacketLength + 63) & 0xFFFFFFFFFFFFFFC0LL;
    if ( v22 >= 0x4C1 )
    {
      v12 = CFSTR("DNSCrypt UDP query requires TCP");
LABEL_15:
      v13 = v6;
      v14 = 5;
      goto LABEL_7;
    }
  }
  v24 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v22 - 68));
  memcpy(
    -[NSMutableData mutableBytes](objc_retainAutorelease(v24), "mutableBytes"),
    objc_msgSend(objc_retainAutorelease(v10), "bytes"),
    (size_t)objc_msgSend(v10, "length"));
  v25 = -[NSMutableData mutableBytes](objc_retainAutorelease(v24), "mutableBytes");
  *((_BYTE *)objc_msgSend(v10, "length") + (_QWORD)v25) = 0x80;
  v41 = 0;
  v42 = 0;
  v43 = 0;
  randombytes_buf(&v41, 12);
  v26 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v41, 12));
  v27 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v22));
  v28 = -[NSMutableData mutableBytes](objc_retainAutorelease(v27), "mutableBytes");
  *(_QWORD *)v28 = *(_QWORD *)self->_clientMagic;
  v29 = *(_OWORD *)&self->_clientPublicKey[16];
  *(_OWORD *)(v28 + 8) = *(_OWORD *)self->_clientPublicKey;
  *(_OWORD *)(v28 + 24) = v29;
  *((_QWORD *)v28 + 5) = v41;
  *((_DWORD *)v28 + 12) = v42;
  construction = self->_construction;
  v31 = -[NSMutableData bytes](objc_retainAutorelease(v24), "bytes");
  v32 = -[NSMutableData length](v24, "length");
  v36 = (__int64)(v28 + 52);
  sharedKey = self->_sharedKey;
  if ( construction == 2 )
    v38 = crypto_box_curve25519xchacha20poly1305_easy_afternm(
            v36,
            (__int64)v31,
            v32,
            (__int64)&v41,
            (__int64)sharedKey,
            v33,
            v34,
            v35,
            v41);
  else
    v38 = crypto_box_easy_afternm(v36, (__int64)v31, v32, (__int64)&v41, (__int64)sharedKey, v33, v34, v35, v41);
  v39 = v38;
  sodium_memzero(&v41, 0x18u);
  if ( v39 )
  {
    sub_1000796BC(v6, 6, CFSTR("Unable to encrypt DNSCrypt query"));
    v15 = 0;
  }
  else
  {
    if ( a5 )
    {
      v40 = objc_retainAutorelease(v26);
      *a5 = v26;
    }
    v15 = objc_retain(v27);
  }
  objc_release(v27);
  objc_release(v26);
  objc_release(v24);
LABEL_8:
  objc_release(v10);
  return objc_autoreleaseReturnValue(v15);
}