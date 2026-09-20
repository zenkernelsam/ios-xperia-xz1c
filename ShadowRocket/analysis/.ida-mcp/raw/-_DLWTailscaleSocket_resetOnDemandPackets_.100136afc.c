// -[DLWTailscaleSocket resetOnDemandPackets] @ 0x100136afc
void __cdecl -[DLWTailscaleSocket resetOnDemandPackets](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  NSMutableArray *onDemandPackets; // x0
  NSMutableArray *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x23
  void *i; // x24
  void *v10; // x22
  __int128 v11; // [xsp+0h] [xbp-110h] BYREF
  __int128 v12; // [xsp+10h] [xbp-100h]
  __int128 v13; // [xsp+20h] [xbp-F0h]
  __int128 v14; // [xsp+30h] [xbp-E0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retain(self->_onDemandPackets);
  onDemandPackets = self->_onDemandPackets;
  self->_onDemandPackets = 0;
  objc_release(onDemandPackets);
  ++self->_onDemandPacketGeneration;
  v11 = 0u;
  v12 = 0u;
  v13 = 0u;
  v14 = 0u;
  v5 = objc_retain(v3);
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v11,
         v15,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v12;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v12 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(void **)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v10, "isIPv6Packet", (_QWORD)v11) )
          -[DLWLowSocket resetLocalPacket6:](self, "resetLocalPacket6:", v10);
        else
          -[DLWLowSocket resetLocalPacket:](self, "resetLocalPacket:", v10);
      }
      v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v11,
             v15,
             16);
    }
    while ( v7 );
  }
  objc_release(v5);
  objc_release(v5);
}
