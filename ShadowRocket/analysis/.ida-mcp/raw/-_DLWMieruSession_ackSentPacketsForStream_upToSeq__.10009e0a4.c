// -[DLWMieruSession ackSentPacketsForStream:upToSeq:] @ 0x10009e0a4 size=0x1bc
void __cdecl -[DLWMieruSession ackSentPacketsForStream:upToSeq:](DLWMieruSession *self, SEL a2, id a3, unsigned int a4)
{
  id v6; // x19
  void *v7; // x22
  void *v8; // x23
  void *v9; // x23
  void *v10; // x22
  void *v11; // x0
  void *v12; // x23
  __int64 v13; // x26
  void *i; // x27
  void *v15; // x24
  void *v16; // x25
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+48h] [xbp-D8h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "sendBuffer"));
  v8 = objc_msgSend(v7, "count");
  objc_release(v7);
  if ( !v8 )
  {
    if ( -[DLWMieruSession hasPendingUdpRetransmitPackets](self, "hasPendingUdpRetransmitPackets") )
      goto LABEL_15;
LABEL_14:
    -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
    goto LABEL_15;
  }
  v19 = 0u;
  v20 = 0u;
  v17 = 0u;
  v18 = 0u;
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "sendBuffer", 0));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "allKeys"));
  objc_release(v9);
  v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
  if ( v11 )
  {
    v12 = v11;
    v13 = *(_QWORD *)v18;
    do
    {
      for ( i = 0; i != v12; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v18 != v13 )
          objc_enumerationMutation(v10);
        v15 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v15, "unsignedIntValue") < a4 )
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "sendBuffer"));
          objc_msgSend(v16, "removeObjectForKey:", v15);
          objc_release(v16);
        }
      }
      v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    }
    while ( v12 );
  }
  objc_release(v10);
  if ( !-[DLWMieruSession hasPendingUdpRetransmitPackets](self, "hasPendingUdpRetransmitPackets") )
    goto LABEL_14;
  -[DLWMieruSession scheduleUdpRetransmitTimer](self, "scheduleUdpRetransmitTimer");
LABEL_15:
  objc_release(v6);
}