// -[DLWMuxSocket doReadData:] @ 0x10004fa28
void __cdecl -[DLWMuxSocket doReadData:](DLWMuxSocket *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  unsigned __int64 bytesToAck; // x2
  void *v7; // x22
  char *v8; // x23
  int v9; // w26
  GCDAsyncReadPacket *v10; // x0
  void *v11; // x0
  size_t v12; // x21
  bool v13; // cc
  size_t v14; // x22
  GCDAsyncReadPacket *v15; // x8
  unsigned __int64 readLength; // x9
  id v17; // x22
  GCDAsyncReadPacket *v18; // x8
  id v19; // x0
  void *v20; // x23
  NSObject *v21; // x24
  signed __int64 tag; // x25
  void *v23; // x0
  GCDAsyncReadPacket *currentRead; // x8
  unsigned __int64 maxLength; // x9
  id WeakRetained; // x21
  GCDAsyncReadPacket *v27; // x22
  NSObject *delegateQueue; // x23
  GCDAsyncReadPacket *v29; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-C8h] BYREF
  id v31; // [xsp+28h] [xbp-A8h]
  DLWMuxSocket *v32; // [xsp+30h] [xbp-A0h]
  size_t v33; // [xsp+38h] [xbp-98h]
  signed __int64 v34; // [xsp+40h] [xbp-90h]
  _QWORD v35[4]; // [xsp+48h] [xbp-88h] BYREF
  id v36; // [xsp+68h] [xbp-68h]
  DLWMuxSocket *v37; // [xsp+70h] [xbp-60h]
  id v38; // [xsp+78h] [xbp-58h]
  id v39; // [xsp+80h] [xbp-50h]
  bool v40; // [xsp+8Fh] [xbp-41h] BYREF

  v4 = objc_retain(a3);
  v5 = v4;
  bytesToAck = self->bytesToAck;
  if ( bytesToAck > 0x10000 || !v4 && bytesToAck )
  {
    -[DLWMuxConnection didAckWithLength:](self->connection, "didAckWithLength:");
    self->bytesToAck = 0;
  }
  if ( self->currentRead && (self->flags & 8) == 0 )
  {
    v40 = 0;
    v7 = -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
    if ( v5 && objc_msgSend(v5, "length") )
    {
      if ( !v7 )
      {
        currentRead = self->currentRead;
        if ( !currentRead->term && currentRead->bufferOwner && !currentRead->readLength && !currentRead->bytesDone )
        {
          WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
          if ( self->delegateQueue && (*(_BYTE *)&self->delegateFlags & 2) != 0 )
          {
            v27 = objc_retain(self->currentRead);
            delegateQueue = (NSObject *)self->delegateQueue;
            v35[0] = _NSConcreteStackBlock;
            v35[1] = 3254779904LL;
            v35[2] = sub_10004FFE8;
            v35[3] = &unk_1007188C0;
            v36 = objc_retain(WeakRetained);
            v37 = self;
            v38 = objc_retain(v5);
            v39 = v27;
            v29 = objc_retain(v27);
            dispatch_async(delegateQueue, v35);
            objc_release(v39);
            objc_release(v38);
            objc_release(v36);
            objc_release(v29);
          }
          self->bytesToAck += (unsigned __int64)objc_msgSend(v5, "length");
          -[DLWMuxSocket endCurrentRead](self, "endCurrentRead");
          v23 = WeakRetained;
          goto LABEL_37;
        }
        v8 = (char *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
        v7 = objc_msgSend(v5, "length");
        v9 = 0;
LABEL_17:
        v10 = self->currentRead;
        if ( v10->term )
          v11 = -[GCDAsyncReadPacket readLengthForTermWithReadBuffer:availableBytes:found:](
                  v10,
                  "readLengthForTermWithReadBuffer:availableBytes:found:",
                  v8,
                  v7,
                  &v40);
        else
          v11 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](v10, "readLengthForNonTermWithHint:", v7);
        v12 = (size_t)v11;
        -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
          self->currentRead,
          "ensureCapacityForAdditionalDataOfLength:",
          v11);
        memcpy(
          (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
        + self->currentRead->startOffset
        + self->currentRead->bytesDone,
          v8,
          v12);
        if ( v9 )
        {
          -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v12);
          -[GCDAsyncSocketPreBuffer freeIfNeeded](self->preBuffer, "freeIfNeeded");
        }
        else
        {
          v13 = (unsigned __int64)v7 > v12;
          v14 = (size_t)v7 - v12;
          if ( v13 )
          {
            -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", v14);
            memcpy(
              -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"),
              (char *)objc_msgSend(objc_retainAutorelease(v5), "bytes") + v12,
              v14);
            -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v14);
          }
        }
        self->currentRead->bytesDone += v12;
        v15 = self->currentRead;
        readLength = v15->readLength;
        if ( readLength )
        {
LABEL_26:
          v40 = v15->bytesDone == readLength;
          if ( !v40 )
          {
LABEL_27:
            v17 = 0;
            goto LABEL_28;
          }
LABEL_40:
          -[DLWMuxSocket completeCurrentRead](self, "completeCurrentRead");
LABEL_41:
          if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
            -[DLWMuxSocket maybeDequeueRead](self, "maybeDequeueRead");
LABEL_43:
          if ( (self->flags & 0x4000) != 0 )
            -[DLWMuxSocket doReadEOF](self, "doReadEOF");
          goto LABEL_45;
        }
        if ( v15->term )
        {
          if ( v40 )
            goto LABEL_40;
          maxLength = v15->maxLength;
          if ( !maxLength || v15->bytesDone < maxLength )
            goto LABEL_27;
          v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSocket readMaxedOutError](self, "readMaxedOutError"));
          if ( v40 )
          {
LABEL_58:
            -[DLWMuxSocket completeCurrentRead](self, "completeCurrentRead");
            if ( v17 )
              goto LABEL_36;
            goto LABEL_41;
          }
        }
        else
        {
          readLength = v15->maxLength;
          if ( readLength )
            goto LABEL_26;
          v17 = 0;
          v40 = 0;
        }
LABEL_28:
        v18 = self->currentRead;
        if ( v18->readLength || v18->term )
        {
          if ( v12 )
          {
            v19 = objc_loadWeakRetained((id *)&self->delegate);
            v20 = v19;
            v21 = (NSObject *)self->delegateQueue;
            if ( v21 && (*(_BYTE *)&self->delegateFlags & 4) != 0 )
            {
              tag = self->currentRead->tag;
              block[0] = _NSConcreteStackBlock;
              block[1] = 3254779904LL;
              block[2] = sub_10005002C;
              block[3] = &unk_100718B80;
              v31 = objc_retain(v19);
              v32 = self;
              v33 = v12;
              v34 = tag;
              dispatch_async(v21, block);
              objc_release(v31);
            }
            objc_release(v20);
          }
LABEL_35:
          if ( v17 )
          {
LABEL_36:
            -[DLWMuxSocket closeWithError:](self, "closeWithError:", v17);
            v23 = v17;
LABEL_37:
            objc_release(v23);
            goto LABEL_45;
          }
          goto LABEL_43;
        }
        v40 = v12 != 0;
        if ( !v12 )
          goto LABEL_35;
        goto LABEL_58;
      }
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
        self->preBuffer,
        "ensureCapacityForWrite:",
        objc_msgSend(v5, "length"));
      memcpy(
        -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"),
        objc_msgSend(objc_retainAutorelease(v5), "bytes"),
        (size_t)objc_msgSend(v5, "length"));
      -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", objc_msgSend(v5, "length"));
      v8 = -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer");
      v7 = -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
    }
    else
    {
      if ( !v7 )
        goto LABEL_45;
      v8 = -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer");
    }
    v9 = 1;
    goto LABEL_17;
  }
  if ( v5 && objc_msgSend(v5, "length") )
  {
    -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
      self->preBuffer,
      "ensureCapacityForWrite:",
      objc_msgSend(v5, "length"));
    memcpy(
      -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"),
      objc_msgSend(objc_retainAutorelease(v5), "bytes"),
      (size_t)objc_msgSend(v5, "length"));
    -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", objc_msgSend(v5, "length"));
  }
LABEL_45:
  objc_release(v5);
}
