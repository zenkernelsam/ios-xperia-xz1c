// -[DLWTailscaleSocket revalidateOnDemandPackets] @ 0x10013674c
void __cdecl -[DLWTailscaleSocket revalidateOnDemandPackets](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  NSMutableArray *onDemandPackets; // x0
  NSMutableArray *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x25
  void *v9; // x28
  __int64 v10; // x22
  unsigned __int8 v11; // w23
  bool v12; // w10
  tailscale_client *v13; // x0
  __int64 peer_for_destination; // x0
  __int64 v15; // x1
  int v16; // w8
  int v17; // w27
  __int64 v18; // x24
  __int64 i; // x26
  unsigned int v20; // w8
  unsigned int v21; // w9
  bool v22; // cf
  int v23; // w8
  int v24; // w9
  tailscale_client *tc; // x0
  void *v26; // x0
  unsigned __int8 v27; // [xsp+Fh] [xbp-131h] BYREF
  __int128 v28; // [xsp+10h] [xbp-130h] BYREF
  __int128 v29; // [xsp+20h] [xbp-120h]
  __int128 v30; // [xsp+30h] [xbp-110h]
  __int128 v31; // [xsp+40h] [xbp-100h]
  unsigned __int64 v32; // [xsp+50h] [xbp-F0h] BYREF
  unsigned __int64 v33; // [xsp+58h] [xbp-E8h]
  _BYTE v34[128]; // [xsp+60h] [xbp-E0h] BYREF

  v3 = objc_retain(self->_onDemandPackets);
  onDemandPackets = self->_onDemandPackets;
  self->_onDemandPackets = 0;
  objc_release(onDemandPackets);
  ++self->_onDemandPacketGeneration;
  v28 = 0u;
  v29 = 0u;
  v30 = 0u;
  v31 = 0u;
  v5 = objc_retain(v3);
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v28,
         v34,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v29;
    do
    {
      v9 = 0;
      do
      {
        if ( *(_QWORD *)v29 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(_QWORD *)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)v9);
        v32 = 0;
        v33 = 0;
        v27 = 0;
        if ( -[DLWTailscaleSocket extractDestinationFromPacket:address:isV6:](
               self,
               "extractDestinationFromPacket:address:isV6:",
               v10,
               &v32,
               &v27) )
        {
          v11 = v27;
          if ( (v27 & 1) != 0 )
          {
            if ( (unsigned __int8)v32 != 253
              || BYTE1(v32) != 122
              || BYTE2(v32) != 17
              || BYTE3(v32) != 92
              || BYTE4(v32) != 161
              || BYTE5(v32) != 224 )
            {
LABEL_43:
              tc = self->_tc;
              if ( tc )
              {
                if ( (tailscale_client_has_subnet_route_for_destination(tc, &v32, v27) & 1) != 0 )
                {
LABEL_45:
                  -[DLWTailscaleSocket appendPendingRawPacket:](self, "appendPendingRawPacket:", v10);
                  goto LABEL_48;
                }
                if ( (v27 & 1) != 0 )
                  goto LABEL_41;
              }
              else if ( v27 )
              {
                goto LABEL_41;
              }
              goto LABEL_47;
            }
          }
          else
          {
            v12 = 0;
            if ( (unsigned __int8)v32 == 100 && BYTE1(v32) == 100 && BYTE2(v32) == 100 )
              v12 = BYTE3(v32) == 100;
            if ( v12 || (unsigned __int8)v32 != 100 || (BYTE1(v32) & 0xC0) != 0x40 )
            {
              if ( v12 )
                goto LABEL_45;
              goto LABEL_43;
            }
          }
          v13 = self->_tc;
          if ( v13 )
          {
            peer_for_destination = tailscale_client_find_peer_for_destination(v13, &v32, v27);
            v11 = v27;
            if ( peer_for_destination )
            {
              v16 = *(_DWORD *)(peer_for_destination + 776);
              v17 = (v27 & 1) != 0 ? 128 : 32;
              if ( v16 >= 1 )
              {
                v18 = peer_for_destination + 232;
                for ( i = v16 & (unsigned int)~(v16 >> 31); i; --i )
                {
                  if ( v17 == *(unsigned __int8 *)(v18 + 16) )
                  {
                    if ( (v11 & 1) != 0 )
                    {
                      if ( bswap64(*(_QWORD *)v18) == bswap64(v32) && bswap64(*(_QWORD *)(v18 + 8)) == bswap64(v33) )
                        goto LABEL_45;
                    }
                    else if ( (unsigned int)sub_100136A84(v18, v15) )
                    {
                      v20 = bswap32(*(_DWORD *)(v18 + 12));
                      v21 = bswap32(v32);
                      v22 = v20 >= v21;
                      v23 = v20 > v21;
                      v24 = !v22;
                      if ( v23 == v24 )
                        goto LABEL_45;
                    }
                  }
                  v18 += 17;
                }
              }
            }
          }
          if ( (v11 & 1) != 0 )
          {
LABEL_41:
            -[DLWLowSocket resetLocalPacket6:](self, "resetLocalPacket6:", v10);
            goto LABEL_48;
          }
LABEL_47:
          -[DLWLowSocket resetLocalPacket:](self, "resetLocalPacket:", v10);
        }
LABEL_48:
        v9 = (char *)v9 + 1;
      }
      while ( v9 != v7 );
      v26 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v5,
              "countByEnumeratingWithState:objects:count:",
              &v28,
              v34,
              16);
      v7 = v26;
    }
    while ( v26 );
  }
  objc_release(v5);
  objc_release(v5);
}
