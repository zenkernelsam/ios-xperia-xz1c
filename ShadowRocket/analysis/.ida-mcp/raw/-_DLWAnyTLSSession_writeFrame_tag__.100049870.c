// -[DLWAnyTLSSession writeFrame:tag:] @ 0x100049870 size=0x564
void __cdecl -[DLWAnyTLSSession writeFrame:tag:](DLWAnyTLSSession *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x0
  void *v7; // x25
  unsigned __int16 v8; // w23
  signed int v9; // w19
  DLWAnyTLSPadding *v10; // x22
  unsigned int v11; // w24
  DLWAnyTLSPadding *v12; // x22
  id v13; // x24
  DLWNetworkUsage *v14; // x22
  void *v15; // x0
  unsigned __int64 v16; // x24
  signed int v17; // w23
  __int64 v18; // x20
  __int64 v19; // x8
  signed int v20; // w0
  unsigned int v21; // w26
  int v22; // w27
  NSMutableData *v23; // x25
  DLWChainSocket *v24; // x27
  DLWNetworkUsage *v25; // x27
  DLWChainSocket *v26; // x26
  DLWNetworkUsage *v27; // x26
  _BYTE *v28; // x27
  DLWChainSocket *v29; // x26
  DLWNetworkUsage *v30; // x26
  void *v31; // x0
  DLWChainSocket *v32; // x21
  DLWChainSocket *v33; // x21
  DLWNetworkUsage *v34; // x20
  DLWNetworkUsage *v35; // x23
  DLWNetworkUsage *v36; // [xsp+8h] [xbp-148h]
  id v37; // [xsp+10h] [xbp-140h]
  __int64 v38; // [xsp+18h] [xbp-138h]
  __int16 v39; // [xsp+26h] [xbp-12Ah] BYREF
  int v40; // [xsp+28h] [xbp-128h] BYREF
  char v41; // [xsp+2Fh] [xbp-121h] BYREF
  __int128 v42; // [xsp+30h] [xbp-120h] BYREF
  __int128 v43; // [xsp+40h] [xbp-110h]
  __int128 v44; // [xsp+50h] [xbp-100h]
  __int128 v45; // [xsp+60h] [xbp-F0h]
  _BYTE v46[128]; // [xsp+70h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = v6;
  if ( (self->flags & 2) == 0 )
    goto LABEL_23;
  v8 = self->packetCounter + 1;
  self->packetCounter = v8;
  v9 = (unsigned int)objc_msgSend(v6, "length");
  v10 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession padding](self, "padding"));
  v11 = -[DLWAnyTLSPadding stop](v10, "stop");
  objc_release(v10);
  if ( v11 <= v8 )
  {
    self->flags &= ~2u;
LABEL_23:
    v32 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
    -[DLWChainSocket writeData:withTimeout:tag:](v32, "writeData:withTimeout:tag:", v7, a4, -1.0);
    objc_release(v32);
    v14 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v14, "proxyOutBytes:", objc_msgSend(v7, "length"));
    goto LABEL_24;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession padding](self, "padding"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding generateRecordPayloadSizesForPacket:](v12, "generateRecordPayloadSizesForPacket:", v8));
  objc_release(v12);
  v44 = 0u;
  v45 = 0u;
  v42 = 0u;
  v43 = 0u;
  v14 = (DLWNetworkUsage *)objc_retain(v13);
  v15 = -[DLWNetworkUsage countByEnumeratingWithState:objects:count:](
          v14,
          "countByEnumeratingWithState:objects:count:",
          &v42,
          v46,
          16);
  if ( v15 )
  {
    v16 = (unsigned __int64)v15;
    v17 = 0;
    v18 = 0;
    v19 = *(_QWORD *)v43;
    v37 = v7;
    v38 = *(_QWORD *)v43;
    v36 = v14;
    while ( 1 )
    {
      if ( v19 != v38 )
        objc_enumerationMutation(v14);
      v20 = (unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v42 + 1) + 8 * v18), "intValue");
      if ( v20 == -1 )
      {
        if ( v9 == v17 )
        {
          v35 = v14;
          v7 = v37;
          goto LABEL_29;
        }
      }
      else
      {
        v21 = v20;
        v22 = v20 - (v9 - v17);
        if ( v20 >= v9 - v17 )
        {
          if ( v9 - v17 < 1 )
          {
            v23 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v20 + 7));
            v28 = -[NSMutableData mutableBytes](objc_retainAutorelease(v23), "mutableBytes");
            bzero(v28, -[NSMutableData length](v23, "length"));
            *v28 = 0;
            *(_DWORD *)(v28 + 1) = 0;
            *(_WORD *)(v28 + 5) = bswap32(v21) >> 16;
            v29 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
            -[DLWChainSocket writeData:withTimeout:tag:](v29, "writeData:withTimeout:tag:", v23, 0, -1.0);
            objc_release(v29);
            v30 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
            -[DLWNetworkUsage proxyOutBytes:](v30, "proxyOutBytes:", -[NSMutableData length](v23, "length"));
            objc_release(v30);
            v17 = v9;
          }
          else
          {
            v23 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
            -[NSMutableData appendBytes:length:](
              v23,
              "appendBytes:length:",
              (char *)objc_msgSend(objc_retainAutorelease(v37), "bytes") + v17,
              (char *)objc_msgSend(v37, "length") - v17);
            if ( v22 >= 8 )
            {
              v41 = 0;
              -[NSMutableData appendBytes:length:](v23, "appendBytes:length:", &v41, 1);
              v40 = 0;
              -[NSMutableData appendBytes:length:](v23, "appendBytes:length:", &v40, 4);
              v39 = bswap32(v22 - 7) >> 16;
              -[NSMutableData appendBytes:length:](v23, "appendBytes:length:", &v39, 2);
              -[NSMutableData increaseLengthBy:](v23, "increaseLengthBy:", (unsigned int)(v22 - 7));
            }
            v26 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
            -[DLWChainSocket writeData:withTimeout:tag:](v26, "writeData:withTimeout:tag:", v23, a4, -1.0);
            objc_release(v26);
            v27 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
            -[DLWNetworkUsage proxyOutBytes:](v27, "proxyOutBytes:", -[NSMutableData length](v23, "length"));
            objc_release(v27);
            v17 = v9;
            v14 = v36;
          }
        }
        else
        {
          v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "subdataWithRange:", v17, v20));
          v24 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
          -[DLWChainSocket writeData:withTimeout:tag:](v24, "writeData:withTimeout:tag:", v23, 0, -1.0);
          objc_release(v24);
          v25 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxyOutBytes:](v25, "proxyOutBytes:", -[NSMutableData length](v23, "length"));
          objc_release(v25);
          v17 += v21;
        }
        objc_release(v23);
      }
      if ( ++v18 >= v16 )
      {
        v31 = -[DLWNetworkUsage countByEnumeratingWithState:objects:count:](
                v14,
                "countByEnumeratingWithState:objects:count:",
                &v42,
                v46,
                16);
        if ( !v31 )
        {
          v7 = v37;
          goto LABEL_27;
        }
        v16 = (unsigned __int64)v31;
        v18 = 0;
      }
      v19 = *(_QWORD *)v43;
    }
  }
  v17 = 0;
LABEL_27:
  objc_release(v14);
  if ( v17 < v9 )
  {
    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "subdataWithRange:", v17, (char *)objc_msgSend(
                                                                                                  v7,
                                                                                                  "length") - v17));
    v33 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
    -[DLWChainSocket writeData:withTimeout:tag:](v33, "writeData:withTimeout:tag:", v35, a4, -1.0);
    objc_release(v33);
    v34 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v34, "proxyOutBytes:", -[DLWNetworkUsage length](v35, "length"));
    objc_release(v34);
LABEL_29:
    objc_release(v35);
  }
LABEL_24:
  objc_release(v14);
  objc_release(v7);
}