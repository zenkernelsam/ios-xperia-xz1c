// -[DLWCloakObfs writePayload:streamId:closing:] @ 0x100017c10
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWCloakObfs writePayload:streamId:closing:](
        DLWCloakObfs *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int8 a5)
{
  int v5; // w23
  __int64 v6; // x25
  id v8; // x19
  unsigned int v9; // w26
  size_t v10; // x24
  unsigned __int64 v11; // x21
  unsigned int v12; // w11
  __int16 v13; // w10
  bool v14; // w9
  char v15; // w8
  __int64 v16; // x11
  NSMutableData *v17; // x21
  char *v18; // x24
  char *v19; // x27
  NSMutableDictionary *v20; // x22
  __int64 v21; // x19
  NSNumber *v22; // x25
  void *v23; // x26
  char *v24; // x28
  char v25; // w26
  NSMutableDictionary *v26; // x22
  NSNumber *v27; // x25
  NSNumber *v28; // x26
  NSNumber *v29; // x0
  char *v30; // x22
  __int64 v31; // x8
  __int64 v32; // x8
  size_t v33; // x22
  __int64 v34; // x22
  char *v35; // x20
  char *v36; // x20
  char *v37; // x0
  char *v38; // x9
  __int16 v40; // [xsp+14h] [xbp-ACh]
  char v41; // [xsp+18h] [xbp-A8h]
  char v42; // [xsp+1Ch] [xbp-A4h]
  __int64 v43; // [xsp+20h] [xbp-A0h]
  char v44; // [xsp+28h] [xbp-98h]
  void *v45; // [xsp+30h] [xbp-90h]
  char *v46; // [xsp+38h] [xbp-88h]
  size_t v47; // [xsp+40h] [xbp-80h]
  int v48; // [xsp+50h] [xbp-70h] BYREF
  __int64 v49; // [xsp+58h] [xbp-68h] BYREF
  int v50; // [xsp+60h] [xbp-60h]

  v5 = a5;
  v6 = *(_QWORD *)&a4;
  v8 = objc_retain(a3);
  if ( -[DLWCloakObfs aeadMethod](self, "aeadMethod") == 1 || -[DLWCloakObfs aeadMethod](self, "aeadMethod") == 2 )
  {
    LOBYTE(v9) = 16;
  }
  else if ( (unsigned __int64)objc_msgSend(v8, "length") > 7 )
  {
    LOBYTE(v9) = 0;
  }
  else
  {
    v9 = 8 - (unsigned int)objc_msgSend(v8, "length");
  }
  if ( -[DLWCloakObfs hasRecordLayer](self, "hasRecordLayer") )
    v10 = 5;
  else
    v10 = 0;
  v43 = (unsigned __int8)v9 + 14LL;
  v11 = (unsigned __int64)objc_msgSend(v8, "length") + v43;
  v47 = (unsigned __int8)v9;
  v44 = v9;
  v45 = v8;
  if ( -[DLWCloakObfs hasRecordLayer](self, "hasRecordLayer") )
  {
    v40 = 0;
    v41 = 0x80;
    v42 = 1;
  }
  else
  {
    v12 = bswap32(v11) >> 16;
    if ( v11 >> 16 )
      v13 = 0;
    else
      v13 = v12;
    v14 = v11 >> 16 != 0;
    if ( v11 >> 16 )
      v15 = 0x80;
    else
      v15 = -2;
    if ( v11 >> 16 )
      v16 = v10;
    else
      v16 = 8;
    if ( v11 <= 0x7D )
    {
      v13 = 0;
      v14 = 1;
    }
    v42 = v14;
    if ( v11 <= 0x7D )
      v15 = v11 | 0x80;
    v40 = v13;
    v41 = v15;
    if ( v11 <= 0x7D )
      v10 = 6;
    else
      v10 = v16;
  }
  v17 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v10 + v11));
  bzero(-[NSMutableData mutableBytes](objc_retainAutorelease(v17), "mutableBytes"), v10);
  v46 = -[NSMutableData mutableBytes](objc_retainAutorelease(v17), "mutableBytes");
  v18 = &v46[v10];
  v19 = v18 + 14;
  v20 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sequenceIds](self, "sequenceIds"));
  v21 = v6;
  v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v6));
  v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", v22));
  v24 = (char *)objc_msgSend(v23, "unsignedIntegerValue");
  objc_release(v23);
  objc_release(v22);
  objc_release(v20);
  v25 = v5;
  if ( v5 )
  {
    v26 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sequenceIds](self, "sequenceIds"));
    v27 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v21));
    -[NSMutableDictionary removeObjectForKey:](v26, "removeObjectForKey:", v27);
  }
  else
  {
    v26 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v24 + 1));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sequenceIds](self, "sequenceIds"));
    v28 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v21));
    -[NSNumber setObject:forKeyedSubscript:](v27, "setObject:forKeyedSubscript:", v26, v28);
    v29 = v28;
    v25 = 0;
    objc_release(v29);
  }
  objc_release(v27);
  objc_release(v26);
  *(_DWORD *)v18 = bswap32(v21);
  *(_QWORD *)(v18 + 4) = bswap64((unsigned __int64)v24);
  v18[12] = v25;
  v18[13] = v44;
  memcpy(v18 + 14, objc_msgSend(objc_retainAutorelease(v45), "bytes"), (size_t)objc_msgSend(v45, "length"));
  if ( -[DLWCloakObfs aeadMethod](self, "aeadMethod") == 1 )
  {
    v48 = 0;
    v30 = (char *)objc_msgSend(v45, "length");
    v31 = *(_QWORD *)v18;
    v50 = *((_DWORD *)v18 + 2);
    v49 = v31;
    sub_1002666DC(self->encryption, 0, 0, self->sessionKey, &v49);
    sub_10026676C(self->encryption, v18 + 14, &v48, v18 + 14, objc_msgSend(v45, "length"));
    sub_100266C4C(self->encryption, &v19[v48], &v48);
    sub_10026651C(self->encryption, 16, 16, &v30[(_QWORD)v19]);
LABEL_32:
    v33 = v47;
    goto LABEL_33;
  }
  if ( -[DLWCloakObfs aeadMethod](self, "aeadMethod") == 2 )
  {
    v32 = *(_QWORD *)v18;
    v50 = *((_DWORD *)v18 + 2);
    v49 = v32;
    sub_100004484(v18 + 14, &v48, v18 + 14, objc_msgSend(v45, "length"), 0, 0, 0, &v49, self->sessionKey);
    goto LABEL_32;
  }
  v33 = v47;
  if ( v44 )
    arc4random_buf((char *)objc_msgSend(v45, "length") + (_QWORD)v19, v47);
LABEL_33:
  crypto_stream_salsa20_xor(v18, v18, 14, (char *)objc_msgSend(v45, "length") + (_QWORD)v19 + v33 - 8, self->salsaKey);
  if ( -[DLWCloakObfs hasRecordLayer](self, "hasRecordLayer") )
  {
    *(_WORD *)v46 = 791;
    v46[2] = 3;
    *(_WORD *)(v46 + 3) = bswap32(v43 + (unsigned int)objc_msgSend(v45, "length")) >> 16;
  }
  else
  {
    *v46 = -126;
    v46[1] = v41;
    if ( (v42 & 1) != 0 )
    {
      v34 = 6;
    }
    else
    {
      *((_WORD *)v46 + 1) = v40;
      v34 = 8;
    }
    v35 = -[NSMutableData mutableBytes](objc_retainAutorelease(v17), "mutableBytes");
    LODWORD(v49) = arc4random_uniform(0xFFFFu);
    v36 = &v35[v34];
    *((_DWORD *)v36 - 1) = v49;
    v37 = -[NSMutableData length](v17, "length");
    if ( v37 != (char *)v34 )
    {
      v38 = 0;
      do
      {
        v38[(_QWORD)v36] ^= *(_BYTE *)((unsigned __int64)&v49 | (unsigned __int8)v38 & 3);
        ++v38;
      }
      while ( &v37[-v34] != v38 );
    }
  }
  objc_release(v45);
  return objc_autoreleaseReturnValue(v17);
}
