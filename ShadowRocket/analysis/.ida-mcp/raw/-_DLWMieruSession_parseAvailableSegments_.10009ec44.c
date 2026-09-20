// -[DLWMieruSession parseAvailableSegments] @ 0x10009ec44 size=0x384
void __cdecl -[DLWMieruSession parseAvailableSegments](DLWMieruSession *self, SEL a2)
{
  NSMutableData *v3; // x20
  _BYTE *v4; // x21
  unsigned __int64 v5; // x26
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x21
  NSMutableData *v8; // x20
  void *v9; // x22
  char *v10; // x22
  DLWMieruCipher *v11; // x23
  unsigned __int8 v12; // w24
  id v13; // x20
  const char *v14; // x1
  __int64 v15; // x25
  unsigned __int64 v16; // x23
  DLWMieruCipher *v17; // x26
  unsigned __int8 v18; // w27
  id v19; // x24
  __int64 v20; // x20
  DLWMieruCipher *v21; // x26
  NSData *v22; // x21
  const __CFString *v23; // x0
  __CFString *v24; // x21
  const __CFString *v25; // x8
  const __CFString *v26; // x0
  __CFString *v27; // x20
  const __CFString *v28; // x2
  const __CFString *v29; // x2
  __int128 v30; // [xsp+0h] [xbp-D0h] BYREF
  __int64 v31; // [xsp+10h] [xbp-C0h]
  id v32; // [xsp+20h] [xbp-B0h] BYREF
  id v33; // [xsp+28h] [xbp-A8h] BYREF
  __int128 v34; // [xsp+30h] [xbp-A0h] BYREF
  __int64 v35; // [xsp+40h] [xbp-90h]
  id v36; // [xsp+48h] [xbp-88h] BYREF
  _OWORD v37[2]; // [xsp+50h] [xbp-80h] BYREF

  if ( -[DLWMieruSession validateIncomingBufferState](self, "validateIncomingBufferState") )
  {
    memset(v37, 0, sizeof(v37));
    while ( 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
      v4 = -[NSMutableData length](v3, "length");
      objc_release(v3);
      v5 = v4 - (_BYTE *)-[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset");
      v6 = -[DLWMieruSession expectedMetadataLength](self, "expectedMetadataLength");
      if ( v5 < v6 )
        return;
      v7 = v6;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
      v9 = -[NSMutableData bytes](objc_retainAutorelease(v8), "bytes");
      v10 = (char *)-[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset") + (_QWORD)v9;
      objc_release(v8);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
      v36 = 0;
      v12 = -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:advanceState:error:](
              v11,
              "decryptBytes:length:intoBuffer:bufferLength:advanceState:error:",
              v10,
              v7,
              v37,
              32,
              0,
              &v36);
      v13 = objc_retain(v36);
      objc_release(v11);
      if ( (v12 & 1) == 0 )
      {
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "localizedDescription"));
        v24 = (__CFString *)v23;
        v25 = CFSTR("mieru decrypt metadata failed");
        goto LABEL_23;
      }
      objc_msgSend_parseMetadataBytes_length_(&v34, self, v14, v37, 32);
      if ( (v34 & 1) == 0 )
        break;
      if ( WORD2(v35) )
        v15 = WORD2(v35) + 16LL;
      else
        v15 = 0;
      v16 = v7 + BYTE3(v35) + BYTE6(v35) + v15;
      if ( v5 < v16 )
        goto LABEL_27;
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
      v33 = v13;
      v18 = -[DLWMieruCipher decryptBytes:length:intoBuffer:bufferLength:advanceState:error:](
              v17,
              "decryptBytes:length:intoBuffer:bufferLength:advanceState:error:",
              v10,
              v7,
              v37,
              32,
              1,
              &v33);
      v19 = objc_retain(v33);
      objc_release(v13);
      objc_release(v17);
      if ( (v18 & 1) == 0 )
      {
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "localizedDescription"));
        v27 = (__CFString *)v26;
        if ( v26 )
          v28 = v26;
        else
          v28 = CFSTR("mieru decrypt metadata failed");
        -[DLWMieruSession closeWithReason:](self, "closeWithReason:", v28);
        objc_release(v27);
        v13 = v19;
        goto LABEL_27;
      }
      if ( WORD2(v35) )
      {
        v20 = BYTE3(v35);
        v21 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
        v32 = v19;
        v22 = (NSData *)objc_retainAutoreleasedReturnValue(
                          -[DLWMieruCipher decryptBytes:length:error:](
                            v21,
                            "decryptBytes:length:error:",
                            &v10[v7 + v20],
                            v15,
                            &v32));
        v13 = objc_retain(v32);
        objc_release(v19);
        objc_release(v21);
        if ( !v22 )
        {
          v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "localizedDescription"));
          v24 = (__CFString *)v23;
          v25 = CFSTR("mieru decrypt payload failed");
LABEL_23:
          if ( v23 )
            v29 = v23;
          else
            v29 = v25;
          -[DLWMieruSession closeWithReason:](self, "closeWithReason:", v29);
          objc_release(v24);
LABEL_27:
          objc_release(v13);
          return;
        }
        -[DLWMieruSession consumeIncomingLength:](self, "consumeIncomingLength:", v16);
        v30 = v34;
        v31 = v35;
        -[DLWMieruSession dispatchParsedMeta:payload:](self, "dispatchParsedMeta:payload:", &v30, v22);
      }
      else
      {
        -[DLWMieruSession consumeIncomingLength:](self, "consumeIncomingLength:", v16);
        v22 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
        v30 = v34;
        v31 = v35;
        -[DLWMieruSession dispatchParsedMeta:payload:](self, "dispatchParsedMeta:payload:", &v30, v22);
        v13 = v19;
      }
      objc_release(v22);
      objc_release(v13);
    }
    -[DLWMieruSession closeWithReason:](self, "closeWithReason:", CFSTR("invalid mieru metadata"));
    goto LABEL_27;
  }
}