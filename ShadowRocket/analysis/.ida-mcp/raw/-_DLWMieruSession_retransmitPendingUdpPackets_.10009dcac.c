// -[DLWMieruSession retransmitPendingUdpPackets] @ 0x10009dcac size=0x3f8
void __cdecl -[DLWMieruSession retransmitPendingUdpPackets](DLWMieruSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x20
  unsigned __int8 v4; // w21
  double Current; // d8
  NSMutableDictionary *v6; // x21
  void *v7; // x25
  char v8; // w20
  __int64 v9; // x21
  void *i; // x28
  void *v11; // x22
  void *v12; // x23
  void *v13; // x24
  void *v14; // x24
  void *v15; // x23
  void *v16; // x0
  void *v17; // x24
  __int64 v18; // x21
  void *j; // x20
  void *v20; // x25
  double v21; // d0
  void *v22; // x26
  unsigned int v23; // w27
  void *v24; // x26
  void *v25; // x27
  void *v26; // x27
  id v27; // x26
  __int64 v28; // [xsp+8h] [xbp-208h]
  id v29; // [xsp+10h] [xbp-200h]
  void *v30; // [xsp+18h] [xbp-1F8h]
  __int128 v31; // [xsp+20h] [xbp-1F0h] BYREF
  __int128 v32; // [xsp+30h] [xbp-1E0h]
  __int128 v33; // [xsp+40h] [xbp-1D0h]
  __int128 v34; // [xsp+50h] [xbp-1C0h]
  __int128 v35; // [xsp+60h] [xbp-1B0h] BYREF
  __int128 v36; // [xsp+70h] [xbp-1A0h]
  __int128 v37; // [xsp+80h] [xbp-190h]
  __int128 v38; // [xsp+90h] [xbp-180h]
  _BYTE v39[128]; // [xsp+A0h] [xbp-170h] BYREF
  _BYTE v40[128]; // [xsp+120h] [xbp-F0h] BYREF

  -[DLWMieruSession setUdpRetransmitScheduledFireTime:](self, "setUdpRetransmitScheduledFireTime:", 0.0);
  if ( !-[DLWMieruSession closed](self, "closed")
    && -[DLWMieruSession udpTransport](self, "udpTransport")
    && (v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket")),
        v4 = -[DLWDispatchUDPSocket isConnected](v3, "isConnected"),
        objc_release(v3),
        (v4 & 1) != 0) )
  {
    Current = CFAbsoluteTimeGetCurrent();
    v35 = 0u;
    v36 = 0u;
    v37 = 0u;
    v38 = 0u;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v6, "allValues"));
    objc_release(v6);
    v30 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v35, v40, 16);
    if ( v30 )
    {
      v8 = 0;
      v9 = *(_QWORD *)v36;
      v28 = *(_QWORD *)v36;
      v29 = v7;
      do
      {
        for ( i = 0; i != v30; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v36 != v9 )
            objc_enumerationMutation(v7);
          v11 = *(void **)(*((_QWORD *)&v35 + 1) + 8LL * (_QWORD)i);
          v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "sendBuffer"));
          v13 = objc_msgSend(v12, "count");
          objc_release(v12);
          if ( v13 )
          {
            v33 = 0u;
            v34 = 0u;
            v31 = 0u;
            v32 = 0u;
            v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "sendBuffer"));
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "allValues"));
            objc_release(v14);
            v16 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v31, v39, 16);
            if ( v16 )
            {
              v17 = v16;
              v18 = *(_QWORD *)v32;
              while ( 2 )
              {
                for ( j = 0; j != v17; j = (char *)j + 1 )
                {
                  if ( *(_QWORD *)v32 != v18 )
                    objc_enumerationMutation(v15);
                  v20 = *(void **)(*((_QWORD *)&v31 + 1) + 8LL * (_QWORD)j);
                  objc_msgSend(v20, "nextTxTime");
                  if ( v21 <= Current )
                  {
                    if ( (unsigned __int64)objc_msgSend(v20, "txCount") >= 0x14 )
                    {
                      -[DLWMieruSession closeWithReason:](
                        self,
                        "closeWithReason:",
                        CFSTR("mieru udp retransmit limit reached"));
                      goto LABEL_37;
                    }
                    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "segment"));
                    v23 = (unsigned int)objc_msgSend(v22, "protocolType");
                    objc_release(v22);
                    if ( v23 == 6 )
                    {
                      v24 = objc_msgSend(v11, "nextRecvSeq");
                      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "segment"));
                      objc_msgSend(v25, "setUnAckSeq:", v24);
                      objc_release(v25);
                    }
                    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "segment"));
                    v27 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession serializeSegment:](self, "serializeSegment:", v26));
                    objc_release(v26);
                    if ( !v27 )
                    {
                      -[DLWMieruSession closeWithReason:](
                        self,
                        "closeWithReason:",
                        CFSTR("mieru udp retransmit serialize failed"));
LABEL_36:
                      objc_release(v27);
LABEL_37:
                      objc_release(v15);
                      objc_release(v29);
                      return;
                    }
                    if ( !-[DLWMieruSession sendUdpPacket:wire:retransmission:](
                            self,
                            "sendUdpPacket:wire:retransmission:",
                            v20,
                            v27,
                            1) )
                    {
                      if ( -[DLWMieruSession closed](self, "closed") )
                        goto LABEL_36;
                      objc_msgSend(v20, "setNextTxTime:", CFAbsoluteTimeGetCurrent() + 0.25);
                    }
                    objc_release(v27);
                  }
                }
                v17 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v31, v39, 16);
                if ( v17 )
                  continue;
                break;
              }
            }
            objc_release(v15);
            v8 = 1;
            v9 = v28;
            v7 = v29;
          }
        }
        v30 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v35, v40, 16);
      }
      while ( v30 );
      objc_release(v7);
      if ( (v8 & 1) != 0 )
      {
        -[DLWMieruSession scheduleUdpRetransmitTimer](self, "scheduleUdpRetransmitTimer");
        return;
      }
    }
    else
    {
      objc_release(v7);
    }
    -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
  }
  else
  {
    -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
  }
}