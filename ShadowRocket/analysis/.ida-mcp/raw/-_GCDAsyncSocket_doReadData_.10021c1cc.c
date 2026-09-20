// -[GCDAsyncSocket doReadData] @ 0x10021c1cc
void __cdecl -[GCDAsyncSocket doReadData](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncSocketPreBuffer *v3; // x0
  GCDAsyncSocketPreBuffer *preBuffer; // x8
  unsigned int flags; // w8
  bool v6; // zf
  unsigned __int64 socketFDBytesAvailable; // x22
  char *v8; // x20
  size_t v9; // x8
  unsigned int v10; // w8
  GCDAsyncReadPacket *currentRead; // x20
  void *v12; // x0
  size_t v13; // x20
  id v14; // x21
  GCDAsyncReadPacket *v15; // x8
  unsigned __int64 readLength; // x9
  bool v17; // w8
  unsigned int v18; // w8
  int v19; // w23
  _BOOL4 v20; // w24
  int v21; // w27
  unsigned int v22; // w25
  GCDAsyncReadPacket *v23; // x0
  void *v24; // x0
  unsigned __int64 v25; // x9
  unsigned __int64 maxLength; // x9
  __int64 v27; // x2
  unsigned __int64 v28; // x24
  char *v29; // x23
  size_t v30; // x21
  __int64 socket4FD; // x22
  ssize_t v32; // x22
  GCDAsyncSocketPreBuffer *v33; // x24
  GCDAsyncSocketPreBuffer *v34; // x25
  size_t v35; // x8
  int v36; // w8
  unsigned __int64 v37; // x8
  ssize_t v38; // x25
  __int64 v39; // x21
  signed __int64 v40; // x0
  unsigned __int64 v41; // x0
  size_t v42; // x24
  char *v43; // x25
  unsigned __int64 v44; // x9
  bool v45; // cf
  GCDAsyncSocketPreBuffer *sslPreBuffer; // x0
  GCDAsyncReadPacket *v47; // x0
  bool v48; // w8
  GCDAsyncSocketPreBuffer *v49; // x22
  GCDAsyncSocketPreBuffer *v50; // x23
  GCDAsyncReadPacket *v51; // x8
  id WeakRetained; // x0
  void *v53; // x22
  NSObject *delegateQueue; // x23
  signed __int64 tag; // x24
  size_t v56; // x22
  __int64 v57; // x0
  size_t v58; // x24
  GCDAsyncReadPacket *v59; // x8
  unsigned __int64 v60; // x9
  id v61; // x22
  void **v62; // [xsp+0h] [xbp-A0h] BYREF
  __int64 v63; // [xsp+8h] [xbp-98h]
  __int64 (__fastcall *v64)(); // [xsp+10h] [xbp-90h]
  void *v65; // [xsp+18h] [xbp-88h]
  id v66; // [xsp+20h] [xbp-80h]
  GCDAsyncSocket *v67; // [xsp+28h] [xbp-78h]
  size_t v68; // [xsp+30h] [xbp-70h]
  signed __int64 v69; // [xsp+38h] [xbp-68h]
  char v70; // [xsp+46h] [xbp-5Ah] BYREF
  bool v71; // [xsp+47h] [xbp-59h] BYREF
  size_t bufferSize; // [xsp+48h] [xbp-58h] BYREF

  if ( !self->preBuffer )
  {
    v3 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
           objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
           "initWithCapacity:",
           4096);
    preBuffer = self->preBuffer;
    self->preBuffer = v3;
    objc_release(preBuffer);
  }
  flags = self->flags;
  if ( self->currentRead )
    v6 = (self->flags & 8) == 0;
  else
    v6 = 0;
  if ( !v6 )
  {
    if ( (flags & 0x2000) != 0
      && ((self->config & 0x40) == 0 || !-[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn")) )
    {
      -[GCDAsyncSocket flushSSLBuffers](self, "flushSSLBuffers");
    }
    if ( self->socketFDBytesAvailable )
      -[GCDAsyncSocket suspendReadSource](self, "suspendReadSource");
    return;
  }
  socketFDBytesAvailable = self->socketFDBytesAvailable;
  if ( (flags & 0x2000) != 0
    && ((self->config & 0x40) == 0 || !-[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn")) )
  {
    v8 = (char *)-[GCDAsyncSocketPreBuffer availableBytes](self->sslPreBuffer, "availableBytes")
       + socketFDBytesAvailable;
    bufferSize = 0;
    if ( (self->config & 0x20) != 0 )
    {
      v9 = (int)sub_10035D164(self->opensslContext->var0);
    }
    else
    {
      SSLGetBufferedReadSize(self->sslContext, &bufferSize);
      v9 = bufferSize;
    }
    socketFDBytesAvailable = (unsigned __int64)&v8[v9];
  }
  if ( !socketFDBytesAvailable && !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
  {
    -[GCDAsyncSocket resumeReadSource](self, "resumeReadSource");
    return;
  }
  v10 = self->flags;
  if ( (v10 & 0x800) == 0 )
  {
    v71 = 0;
    if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
    {
      currentRead = self->currentRead;
      if ( currentRead->term )
        v12 = -[GCDAsyncReadPacket readLengthForTermWithPreBuffer:found:](
                self->currentRead,
                "readLengthForTermWithPreBuffer:found:",
                self->preBuffer,
                &v71);
      else
        v12 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](
                currentRead,
                "readLengthForNonTermWithHint:",
                -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes"));
      v13 = (size_t)v12;
      -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
        self->currentRead,
        "ensureCapacityForAdditionalDataOfLength:",
        v12);
      memcpy(
        (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
      + self->currentRead->startOffset
      + self->currentRead->bytesDone,
        -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
        v13);
      -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v13);
      self->currentRead->bytesDone += v13;
      v15 = self->currentRead;
      readLength = v15->readLength;
      if ( readLength )
      {
        v14 = 0;
        v17 = v15->bytesDone == readLength;
LABEL_36:
        v71 = v17;
        goto LABEL_37;
      }
      if ( !v15->term )
      {
        maxLength = v15->maxLength;
        if ( maxLength )
          v17 = v15->bytesDone == maxLength;
        else
          v17 = 0;
        v14 = 0;
        goto LABEL_36;
      }
      if ( !v71 )
      {
        v25 = v15->maxLength;
        if ( v25 )
        {
          if ( v15->bytesDone >= v25 )
          {
            v14 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket readMaxedOutError](self, "readMaxedOutError"));
LABEL_37:
            v18 = self->flags;
            v19 = v71 || v14 != 0;
            v20 = (v18 & 0x4000) == 0 && socketFDBytesAvailable == 0;
            if ( v71 || v14 != 0 )
            {
              v21 = 0;
              v22 = (self->flags & 0x4000) >> 14;
              goto LABEL_122;
            }
            if ( (v18 & 0x4000) != 0 )
            {
              v21 = 0;
              v14 = 0;
              LOBYTE(v22) = 1;
              goto LABEL_122;
            }
            if ( !socketFDBytesAvailable )
            {
              LOBYTE(v22) = 0;
              v14 = 0;
              v21 = 1;
              goto LABEL_122;
            }
            v70 = 0;
            if ( (v18 & 0x2000) == 0
              || (self->config & 0x40) != 0 && -[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn") )
            {
              v23 = self->currentRead;
              if ( v23->term )
                v24 = -[GCDAsyncReadPacket readLengthForTermWithHint:shouldPreBuffer:](
                        v23,
                        "readLengthForTermWithHint:shouldPreBuffer:",
                        socketFDBytesAvailable,
                        &v70);
              else
                v24 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](
                        v23,
                        "readLengthForNonTermWithHint:",
                        socketFDBytesAvailable);
              v30 = (size_t)v24;
              if ( v70 == 1 )
              {
                -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", v24);
                v29 = -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer");
              }
              else
              {
                -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
                  self->currentRead,
                  "ensureCapacityForAdditionalDataOfLength:",
                  v24);
                v29 = (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
                    + self->currentRead->startOffset
                    + self->currentRead->bytesDone;
              }
              socket4FD = (unsigned int)self->socket4FD;
              if ( (_DWORD)socket4FD == -1 )
              {
                socket4FD = (unsigned int)self->socket6FD;
                if ( (_DWORD)socket4FD == -1 )
                  socket4FD = (unsigned int)self->socketUN;
              }
              bufferSize = self->socketFDBytesAvailable;
              if ( (self->config & 0x100) != 0 )
              {
                if ( (v70 & 1) == 0 )
                {
                  v33 = self->preBuffer;
                  v34 = objc_retainAutoreleasedReturnValue(-[GCDShadowTLSParser preBuffer](self->shadowtls, "preBuffer"));
                  -[GCDAsyncSocketPreBuffer reuse:](v33, "reuse:", v34);
                  objc_release(v34);
                }
                v32 = -[GCDShadowTLSParser read:buffer:length:processed:](
                        self->shadowtls,
                        "read:buffer:length:processed:",
                        socket4FD,
                        v29,
                        v30,
                        &bufferSize);
              }
              else
              {
                v32 = read(socket4FD, v29, v30);
                bufferSize = v32 & ~(v32 >> 63);
              }
              if ( v32 < 0 )
              {
                v36 = *__error();
                v21 = v36 == 35;
                if ( v36 == 35 )
                  v14 = 0;
                else
                  v14 = objc_retainAutoreleasedReturnValue(
                          -[GCDAsyncSocket errorWithErrno:reason:](
                            self,
                            "errorWithErrno:reason:",
                            (unsigned int)*__error(),
                            CFSTR("Error in read() function")));
                v32 = 0;
                LOBYTE(v22) = 0;
                self->socketFDBytesAvailable = 0;
LABEL_118:
                if ( !v32 )
                  goto LABEL_122;
                v47 = self->currentRead;
                if ( v47->readLength )
                {
                  v47->bytesDone += v32;
                  v13 += v32;
                  v48 = self->currentRead->bytesDone == self->currentRead->readLength;
LABEL_121:
                  v71 = v48;
                  goto LABEL_122;
                }
                if ( !v47->term )
                {
                  if ( v70 )
                  {
                    -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v32);
                    -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
                      self->currentRead,
                      "ensureCapacityForAdditionalDataOfLength:",
                      v32);
                    memcpy(
                      (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
                    + self->currentRead->startOffset
                    + self->currentRead->bytesDone,
                      -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
                      v32);
                    -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v32);
                    v47 = self->currentRead;
                  }
                  v47->bytesDone += v32;
                  v13 += v32;
                  v48 = 1;
                  goto LABEL_121;
                }
                if ( (v70 & 1) != 0 )
                {
                  -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v32);
                  v56 = -[GCDAsyncReadPacket readLengthForTermWithPreBuffer:found:](
                          self->currentRead,
                          "readLengthForTermWithPreBuffer:found:",
                          self->preBuffer,
                          &v71);
                  -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
                    self->currentRead,
                    "ensureCapacityForAdditionalDataOfLength:",
                    v56);
                  memcpy(
                    (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
                  + self->currentRead->startOffset
                  + self->currentRead->bytesDone,
                    -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
                    v56);
                  -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v56);
                  self->currentRead->bytesDone += v56;
                  v13 += v56;
                  if ( v71 )
                    goto LABEL_122;
                  goto LABEL_161;
                }
                v57 = -[GCDAsyncReadPacket searchForTermAfterPreBuffering:](v47, "searchForTermAfterPreBuffering:", v32);
                if ( v57 )
                {
                  v58 = v57;
                  if ( v57 < 1 )
                  {
                    self->currentRead->bytesDone += v32;
                    v71 = 0;
                    v13 += v32;
LABEL_161:
                    v59 = self->currentRead;
                    v60 = v59->maxLength;
                    if ( v60 && v59->bytesDone >= v60 )
                    {
                      v61 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket readMaxedOutError](self, "readMaxedOutError"));
                      objc_release(v14);
                      v14 = v61;
                    }
LABEL_122:
                    if ( (self->config & 0x100) != 0
                      && -[GCDShadowTLSParser hasBytesToRead](self->shadowtls, "hasBytesToRead") )
                    {
                      v49 = self->preBuffer;
                      v50 = objc_retainAutoreleasedReturnValue(-[GCDShadowTLSParser preBuffer](self->shadowtls, "preBuffer"));
                      -[GCDAsyncSocketPreBuffer swap:](v49, "swap:", v50);
                      objc_release(v50);
                    }
                    if ( v71 )
                    {
LABEL_126:
                      -[GCDAsyncSocket completeCurrentRead](self, "completeCurrentRead");
                      if ( !v14 )
                      {
                        if ( (v22 & 1) != 0
                          && !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
                        {
LABEL_140:
                          -[GCDAsyncSocket doReadEOF](self, "doReadEOF", v62, v63, v64, v65);
                          goto LABEL_151;
                        }
                        -[GCDAsyncSocket maybeDequeueRead](self, "maybeDequeueRead");
LABEL_139:
                        if ( (v22 & 1) == 0 )
                        {
                          if ( v21 )
                          {
                            if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
                              -[GCDAsyncSocket doReadData](self, "doReadData");
                            else
                              -[GCDAsyncSocket resumeReadSource](self, "resumeReadSource");
                          }
                          goto LABEL_151;
                        }
                        goto LABEL_140;
                      }
LABEL_138:
                      -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v14, v62, v63, v64, v65);
LABEL_151:
                      objc_release(v14);
                      return;
                    }
                    v51 = self->currentRead;
                    if ( v51->readLength || v51->term )
                    {
                      if ( v13 )
                      {
                        WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
                        v53 = WeakRetained;
                        delegateQueue = (NSObject *)self->delegateQueue;
                        if ( delegateQueue && (*(_WORD *)&self->delegateFlags & 0x20) != 0 )
                        {
                          tag = self->currentRead->tag;
                          v62 = _NSConcreteStackBlock;
                          v63 = 3254779904LL;
                          v64 = sub_10021CE00;
                          v65 = &unk_100718B80;
                          v66 = objc_retain(WeakRetained);
                          v67 = self;
                          v68 = v13;
                          v69 = tag;
                          dispatch_async(delegateQueue, &v62);
                          objc_release(v66);
                        }
                        objc_release(v53);
                        v21 = 1;
                      }
                    }
                    else
                    {
                      v71 = v13 != 0;
                      if ( v13 )
                        goto LABEL_126;
                    }
                    if ( !v14 )
                      goto LABEL_139;
                    goto LABEL_138;
                  }
                  v32 -= v57;
                  -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", v57);
                  memcpy(-[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"), &v29[v32], v58);
                  -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v58);
                }
                self->currentRead->bytesDone += v32;
                v71 = 1;
                v13 += v32;
                goto LABEL_122;
              }
              v35 = bufferSize;
              if ( !(v32 | bufferSize) )
              {
                v32 = 0;
                v21 = 0;
                v14 = 0;
                self->socketFDBytesAvailable = 0;
LABEL_117:
                LOBYTE(v22) = 1;
                goto LABEL_118;
              }
              self->countOfBytesReceived += v32;
              if ( v35 >= v30 )
              {
                v44 = self->socketFDBytesAvailable;
                v45 = v44 >= v35;
                v37 = v44 - v35;
                v21 = v37 == 0 || !v45;
                if ( !v45 )
                  v37 = 0;
              }
              else
              {
                v37 = 0;
                v21 = 1;
              }
              self->socketFDBytesAvailable = v37;
              if ( (self->config & 0x40) != 0 )
                v32 = -[GCDXTLSParser readBytes:length:](self->xtlsParser, "readBytes:length:", v29, v32);
            }
            else
            {
              v21 = v20 & ~v19;
              if ( socketFDBytesAvailable == self->socketFDBytesAvailable )
                v27 = 4096;
              else
                v27 = socketFDBytesAvailable - self->socketFDBytesAvailable;
              v28 = -[GCDAsyncReadPacket optimalReadLengthWithDefault:shouldPreBuffer:](
                      self->currentRead,
                      "optimalReadLengthWithDefault:shouldPreBuffer:",
                      v27,
                      &v70);
              if ( v70 == 1 )
              {
                -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", v28);
                v29 = -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer");
              }
              else
              {
                -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
                  self->currentRead,
                  "ensureCapacityForAdditionalDataOfLength:",
                  v28);
                v29 = (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
                    + self->currentRead->startOffset
                    + self->currentRead->bytesDone;
              }
              v38 = 0;
              while ( 1 )
              {
                bufferSize = 0;
                v39 = -[GCDAsyncSocket ssl_read:length:processed:](
                        self,
                        "ssl_read:length:processed:",
                        &v29[v38],
                        v28 - v38,
                        &bufferSize);
                v32 = bufferSize + v38;
                if ( (self->config & 0x40) != 0 )
                {
                  if ( bufferSize )
                  {
                    v40 = -[GCDXTLSParser readBytes:length:](self->xtlsParser, "readBytes:length:", &v29[v38]);
                    v32 += v40 - bufferSize;
                    if ( -[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn") )
                      break;
                  }
                }
                if ( !(_DWORD)v39 )
                {
                  v38 = v32;
                  if ( v32 < v28 )
                    continue;
                }
                goto LABEL_107;
              }
              v41 = -[GCDAsyncSocketPreBuffer availableBytes](self->sslPreBuffer, "availableBytes");
              if ( v41 )
              {
                v42 = v41;
                v43 = -[GCDAsyncSocketPreBuffer readBuffer](self->sslPreBuffer, "readBuffer");
                if ( v70 == 1 )
                {
                  -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
                    self->preBuffer,
                    "ensureCapacityForWrite:",
                    v42 + v32);
                  v29 = -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer");
                }
                else
                {
                  -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
                    self->currentRead,
                    "ensureCapacityForAdditionalDataOfLength:",
                    v42 + v32);
                  v29 = (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
                      + self->currentRead->startOffset
                      + self->currentRead->bytesDone;
                }
                memcpy(&v29[v32], v43, v42);
                v32 += -[GCDXTLSParser readBytes:length:](self->xtlsParser, "readBytes:length:", v43, v42);
              }
              sslPreBuffer = self->sslPreBuffer;
              self->sslPreBuffer = 0;
              objc_release(sslPreBuffer);
LABEL_107:
              if ( (int)v39 <= -9804 )
              {
                if ( (_DWORD)v39 != -9806 )
                {
                  if ( (_DWORD)v39 != -9805 )
                    goto LABEL_115;
LABEL_114:
                  LOBYTE(v22) = 0;
                  v14 = 0;
                  v21 = 1;
                  goto LABEL_118;
                }
                v14 = 0;
                self->sslErrCode = -9806;
                goto LABEL_117;
              }
              if ( (_DWORD)v39 == -9803 )
                goto LABEL_114;
              if ( (_DWORD)v39 )
              {
LABEL_115:
                v14 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", v39));
                LOBYTE(v22) = 0;
                goto LABEL_118;
              }
            }
            LOBYTE(v22) = 0;
            v14 = 0;
            goto LABEL_118;
          }
        }
      }
    }
    else
    {
      v13 = 0;
    }
    v14 = 0;
    goto LABEL_37;
  }
  if ( (v10 & 0x1000) != 0 )
  {
    if ( self->lastSSLHandshakeError == -9803 )
      -[GCDAsyncSocket ssl_continueSSLHandshake](self, "ssl_continueSSLHandshake");
  }
  else
  {
    -[GCDAsyncSocket suspendReadSource](self, "suspendReadSource");
  }
}
