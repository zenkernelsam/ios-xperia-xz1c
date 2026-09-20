// -[DLWKcpSession update:length:] @ 0x10016e8c8 size=0x354
bool __cdecl -[DLWKcpSession update:length:](DLWKcpSession *self, SEL a2, char *a3, unsigned __int64 a4)
{
  unsigned __int64 v4; // x20
  DLWKcpBlockCrypt *block; // x0
  char *v8; // x0
  char *v9; // x22
  uLong v10; // x22
  __int64 v11; // x24
  unsigned __int64 overheadSize; // x24
  unsigned __int8 *v13; // x22
  unsigned __int64 v14; // x2
  int v15; // w8
  unsigned __int16 ***v16; // x20
  __int64 v17; // x21
  unsigned __int16 *v18; // x8
  unsigned __int64 v19; // x9
  unsigned __int64 v20; // x10
  DLWLogger *v22; // x21
  NSString *v23; // x19
  NSString *v24; // x0
  NSString *v25; // x22
  DLWLogger *v26; // x0
  DLWLogger *v28; // x20
  NSString *v29; // x21
  std::__shared_weak_count *v30; // x19
  unsigned __int64 *p_shared_owners; // x8
  unsigned __int64 v32; // x9
  __int64 v33[3]; // [xsp+20h] [xbp-70h] BYREF
  __int64 v34; // [xsp+38h] [xbp-58h] BYREF
  _QWORD *v35; // [xsp+40h] [xbp-50h]
  std::__shared_weak_count *v36; // [xsp+48h] [xbp-48h]
  __int64 *v37; // [xsp+58h] [xbp-38h] BYREF

  v4 = a4;
  block = self->block;
  if ( !block )
  {
LABEL_4:
    if ( self->aeadMode
      || (v10 = crc32(0, (const Bytef *)&a3[self->noceSize + 4], (int)v4 - LODWORD(self->overheadSize)),
          v11 = *(unsigned int *)&a3[self->noceSize],
          (_DWORD)v11 == (_DWORD)v10) )
    {
      overheadSize = self->overheadSize;
      v13 = (unsigned __int8 *)(v4 - overheadSize);
      if ( v4 > overheadSize )
      {
        if ( !-[DLWKcpSession parityShards](self, "parityShards")
          || self->fec.dataShards < 1
          || self->fec.parityShards <= 0 )
        {
          -[DLWKcpSession kcpInput:length:](self, "kcpInput:length:", &a3[overheadSize], v13);
          return 1;
        }
        FEC::Decode(&v34, (FEC *)&a3[overheadSize], v13, v14);
        v15 = WORD2(v34);
        if ( WORD2(v34) == 241 )
        {
          if ( !v35 )
          {
LABEL_14:
            FEC::Input(v33, &self->fec, (fecPacket *)&v34);
            v16 = (unsigned __int16 ***)v33[0];
            v17 = v33[1];
            while ( v16 != (unsigned __int16 ***)v17 )
            {
              if ( *v16 )
              {
                v18 = **v16;
                v19 = (char *)(*v16)[1] - (char *)v18;
                if ( v19 >= 3 )
                {
                  v20 = *v18;
                  if ( v20 >= 2 && v19 >= v20 )
                    -[DLWKcpSession kcpInput:length:](self, "kcpInput:length:", v18 + 1, v20 - 2);
                }
              }
              v16 += 2;
            }
            v37 = v33;
            sub_100171244(&v37);
LABEL_38:
            v30 = v36;
            if ( v36 )
            {
              p_shared_owners = (unsigned __int64 *)&v36->__shared_owners_;
              do
                v32 = __ldaxr(p_shared_owners);
              while ( __stlxr(v32 - 1, p_shared_owners) );
              if ( !v32 )
              {
                ((void (__fastcall *)(std::__shared_weak_count *))v30->__on_zero_shared)(v30);
                std::__shared_weak_count::__release_weak(v30);
              }
            }
            return 1;
          }
          -[DLWKcpSession kcpInput:length:](self, "kcpInput:length:", *v35 + 2LL, v35[1] - *v35 - 2LL);
          v15 = WORD2(v34);
        }
        if ( (unsigned int)(v15 - 241) > 1 )
          goto LABEL_38;
        goto LABEL_14;
      }
      if ( byte_100804E10 == 1 )
      {
        v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v22,
          "log:format:",
          3,
          CFSTR("kcp session <%@> invalid length => %ld, %ld"),
          v25,
          v4,
          self->overheadSize);
        v24 = v25;
        goto LABEL_29;
      }
    }
    else if ( byte_100804E10 == 1 )
    {
      v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v28,
        "log:format:",
        3,
        CFSTR("kcp session <%@> invalid checksum => %u, %u"),
        v29,
        v10,
        v11);
      objc_release(v29);
      v26 = v28;
      goto LABEL_34;
    }
    return 0;
  }
  v8 = -[DLWKcpBlockCrypt decrypt:length:](block, "decrypt:length:", a3, a4);
  v9 = v8;
  if ( &v8[self->tagSize] == (char *)v4 )
  {
    v4 = (unsigned __int64)v8;
    goto LABEL_4;
  }
  if ( byte_100804E10 == 1 )
  {
    v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v22,
      "log:format:",
      3,
      CFSTR("kcp session <%@> decrypt error outlen => %lu length => %lu"),
      v23,
      v9,
      v4);
    v24 = v23;
LABEL_29:
    objc_release(v24);
    v26 = v22;
LABEL_34:
    objc_release(v26);
  }
  return 0;
}