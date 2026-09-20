// -[DLWSSHSession doWriteData] @ 0x1000e83b8 size=0x644
void __cdecl -[DLWSSHSession doWriteData](DLWSSHSession *self, SEL a2)
{
  NSNumber *v3; // x19
  DLWMuxSessionDelegate *v4; // x20
  NSMutableDictionary *v5; // x23
  void *v6; // x21
  DLWSSHWritePacket *v7; // x8
  unsigned __int64 v8; // x0
  __int64 v9; // x2
  __int64 v10; // x3
  __int64 v11; // x4
  __int64 v12; // x5
  __int64 v13; // x6
  __int64 v14; // x7
  unsigned int v15; // w23
  DLWSSHWritePacket *currentWrite; // x8
  const __CFString *v17; // x2
  char *v18; // x23
  DLWSSHWritePacket *v19; // x8
  unsigned __int64 bytesDone; // x26
  NSUInteger v21; // x0
  __int64 v22; // x4
  __int64 v23; // x5
  __int64 v24; // x6
  __int64 v25; // x7
  DLWSSHWritePacket *v26; // x8
  unsigned __int64 v27; // x3
  ssh_session_st *session; // x0
  DLWSSHWritePacket *v29; // x8
  void *v30; // x24
  NSMutableDictionary *v31; // x23
  unsigned __int64 v32; // x0
  NSMutableIndexSet *v33; // x23
  NSMutableDictionary *v34; // x23
  unsigned __int64 v35; // x0
  NSData *v36; // x23
  const char *v37; // x0
  NSData *v38; // x0
  DLWSSHWritePacket *v39; // x9
  NSData *buffer; // x8
  NSMutableIndexSet *v41; // x23
  NSNumber *v42; // x23
  NSMutableDictionary *v43; // x24
  OS_dispatch_queue *v44; // x22
  NSNumber *v45; // x23
  NSMutableDictionary *v46; // x24
  NSMutableIndexSet *v47; // x23
  void **v48; // [xsp+0h] [xbp-80h] BYREF
  __int64 v49; // [xsp+8h] [xbp-78h]
  __int64 (__fastcall *v50)(); // [xsp+10h] [xbp-70h]
  void *v51; // [xsp+18h] [xbp-68h]
  __int64 v52; // [xsp+20h] [xbp-60h] BYREF
  __int64 v53; // [xsp+28h] [xbp-58h] BYREF
  id location; // [xsp+30h] [xbp-50h] BYREF
  unsigned __int16 v55; // [xsp+3Ah] [xbp-46h] BYREF
  unsigned int v56; // [xsp+3Ch] [xbp-44h] BYREF

  -[DLWSSHSession setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSNumber numberWithUnsignedInt:](
           &OBJC_CLASS___NSNumber,
           "numberWithUnsignedInt:",
           self->currentWrite->streamId));
  v56 = 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession map](self, "map"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v3));
  objc_release(v5);
  if ( v6 )
  {
    v56 = (unsigned int)objc_msgSend(v6, "unsignedIntValue");
  }
  else
  {
    currentWrite = self->currentWrite;
    if ( currentWrite->number )
      goto LABEL_26;
    if ( currentWrite->datagram )
    {
      if ( -[DLWUDPGWChannel currentId](self->udpgw, "currentId") != 0x7FFFFFFFFFFFFFFFLL )
      {
        v45 = objc_retainAutoreleasedReturnValue(
                +[NSNumber numberWithUnsignedInt:](
                  &OBJC_CLASS___NSNumber,
                  "numberWithUnsignedInt:",
                  -[DLWUDPGWChannel currentId](self->udpgw, "currentId")));
        v46 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession map](self, "map"));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v46, "setObject:forKeyedSubscript:", v45, v3);
        objc_release(v46);
        objc_release(v45);
        v47 = objc_retainAutoreleasedReturnValue(-[DLWUDPGWChannel streamIds](self->udpgw, "streamIds"));
        -[NSMutableIndexSet addIndex:](v47, "addIndex:", self->currentWrite->streamId);
        objc_release(v47);
        -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
          v4,
          "muxSession:didWriteDataWithStreamId:",
          self,
          self->currentWrite->streamId);
        if ( -[DLWUDPGWChannel opened](self->udpgw, "opened") )
        {
          LOBYTE(location) = 1;
          v36 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &location, 1));
          -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
            v4,
            "muxSession:didReadData:withStreamId:",
            self,
            v36,
            self->currentWrite->streamId);
          goto LABEL_39;
        }
LABEL_26:
        -[DLWSSHSession completeCurrentWrite](self, "completeCurrentWrite");
        goto LABEL_27;
      }
      currentWrite = self->currentWrite;
    }
    if ( -[NSData length](currentWrite->buffer, "length") <= 2 )
    {
      v17 = CFSTR("invalid tcpip channel destination");
      goto LABEL_41;
    }
    -[NSData getBytes:length:](self->currentWrite->buffer, "getBytes:length:", &v55, 2);
    v55 = bswap32(v55) >> 16;
    v37 = -[NSData bytes](self->currentWrite->buffer, "bytes");
    v53 = 0;
    location = 0;
    if ( (ssh_channel_direct_tcpip_build_open_request(
            (__int64)self->session,
            &v56,
            v37 + 2,
            v55,
            &location,
            &v53,
            self->currentWrite->streamId)
        & 0x80000000) != 0 )
    {
      v17 = CFSTR("tcpip channel open error");
      goto LABEL_41;
    }
    v38 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              location,
              v53,
              1));
    v39 = self->currentWrite;
    buffer = v39->buffer;
    v39->buffer = v38;
    objc_release(buffer);
    if ( self->currentWrite->datagram )
    {
      -[DLWUDPGWChannel setCurrentId:](self->udpgw, "setCurrentId:", v56);
      v41 = objc_retainAutoreleasedReturnValue(-[DLWUDPGWChannel streamIds](self->udpgw, "streamIds"));
      -[NSMutableIndexSet addIndex:](v41, "addIndex:", self->currentWrite->streamId);
      objc_release(v41);
    }
    v42 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v56));
    v43 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession map](self, "map"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v43, "setObject:forKeyedSubscript:", v42, v3);
    objc_release(v43);
    objc_release(v42);
  }
  v7 = self->currentWrite;
  if ( v7->number == 0x7FFFFFFFFFFFFFFFLL )
  {
    v8 = -[DLWUDPGWChannel currentId](self->udpgw, "currentId");
    if ( v8 == v56 )
    {
LABEL_21:
      -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
        v4,
        "muxSession:didWriteDataWithStreamId:",
        self,
        self->currentWrite->streamId);
      if ( self->currentWrite->number == 0x7FFFFFFFFFFFFFFFLL )
      {
        v31 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession map](self, "map"));
        -[NSMutableDictionary removeObjectForKey:](v31, "removeObjectForKey:", v3);
        objc_release(v31);
        v32 = -[DLWUDPGWChannel currentId](self->udpgw, "currentId");
        if ( v32 == v56 )
        {
          v33 = objc_retainAutoreleasedReturnValue(-[DLWUDPGWChannel streamIds](self->udpgw, "streamIds"));
          -[NSMutableIndexSet removeIndex:](v33, "removeIndex:", self->currentWrite->streamId);
          objc_release(v33);
          -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
            v4,
            "muxSession:didDisconnectWithStreamId:",
            self,
            self->currentWrite->streamId);
        }
      }
      if ( (unsigned int)ssh_session_wants_write(self->session) )
        -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
      goto LABEL_26;
    }
    v15 = ssh_channel_close(
            (__int64)self->session,
            v56,
            v9,
            v10,
            v11,
            v12,
            v13,
            v14,
            (__int64)v48,
            v49,
            SBYTE2(v49),
            SBYTE3(v49),
            HIDWORD(v49));
  }
  else
  {
    v18 = -[NSData bytes](v7->buffer, "bytes");
    v19 = self->currentWrite;
    bytesDone = v19->bytesDone;
    v21 = -[NSData length](v19->buffer, "length");
    v26 = self->currentWrite;
    v27 = v21 - v26->bytesDone;
    session = self->session;
    if ( v26->number )
      v15 = ssh_channel_write(
              (__int64)session,
              v56,
              (__int64)&v18[bytesDone],
              v27,
              v22,
              v23,
              v24,
              v25,
              (__int64)v48,
              (char *)v49,
              (__int64)v50,
              (__int64)v51,
              v52,
              v53,
              SWORD2(v53),
              SBYTE6(v53),
              SHIBYTE(v53),
              (char)location,
              SBYTE1(location),
              SBYTE2(location),
              SBYTE3(location),
              SBYTE4(location),
              SBYTE5(location),
              SBYTE6(location),
              SHIBYTE(location));
    else
      v15 = ssh_session_send_open_channel(session, &v18[bytesDone], v27);
  }
  if ( v15 != -2 )
  {
    if ( (v15 & 0x80000000) == 0 )
    {
      if ( v15 )
      {
        v29 = self->currentWrite;
        v30 = (void *)(v29->bytesDone + v15);
        if ( v30 != (void *)-[NSData length](v29->buffer, "length") )
        {
          self->currentWrite->bytesDone += v15;
          objc_initWeak(&location, self);
          v44 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
          v48 = _NSConcreteStackBlock;
          v49 = 3254779904LL;
          v50 = sub_1000E8A10;
          v51 = &unk_100718478;
          objc_copyWeak((id *)&v52, &location);
          dispatch_async((dispatch_queue_t)v44, &v48);
          objc_release(v44);
          objc_destroyWeak((id *)&v52);
          objc_destroyWeak(&location);
          goto LABEL_27;
        }
      }
      goto LABEL_21;
    }
    if ( v15 == -8 )
    {
      v34 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession map](self, "map"));
      -[NSMutableDictionary removeObjectForKey:](v34, "removeObjectForKey:", v3);
      objc_release(v34);
      -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
        v4,
        "muxSession:didDisconnectWithStreamId:",
        self,
        self->currentWrite->streamId);
      v35 = -[DLWUDPGWChannel currentId](self->udpgw, "currentId");
      if ( v35 == v56 )
      {
        v36 = objc_retainAutoreleasedReturnValue(-[DLWUDPGWChannel streamIds](self->udpgw, "streamIds"));
        -[NSData removeIndex:](v36, "removeIndex:", self->currentWrite->streamId);
LABEL_39:
        objc_release(v36);
        goto LABEL_26;
      }
      goto LABEL_26;
    }
    v17 = CFSTR("tcpip channel write error");
LABEL_41:
    -[DLWSSHSession closeWithReason:](self, "closeWithReason:", v17);
    goto LABEL_27;
  }
  self->flags &= ~0x400u;
  if ( (unsigned int)ssh_session_wants_write(self->session) )
    -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
LABEL_27:
  objc_release(v6);
  objc_release(v4);
  objc_release(v3);
}