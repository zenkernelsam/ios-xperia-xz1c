// -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:] @ 0x1001a08ec size=0x2bc
signed __int64 __cdecl -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:](
        DLWHysteriaSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        signed __int64 a5,
        unsigned int a6,
        unsigned __int64 a7)
{
  unsigned int flags; // w8
  signed __int64 result; // x0
  unsigned __int64 v13; // x11
  __int64 v14; // x9
  __int64 v15; // x8
  char *v16; // x26
  unsigned __int64 v17; // x23
  __int64 v18; // x8
  __int64 v19; // x9
  unsigned int v20; // w10
  signed __int64 v21; // x8
  const void *v22; // [xsp+28h] [xbp-B8h]
  __int64 v23; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v24; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v25; // [xsp+40h] [xbp-A0h]
  NSMutableData **p_address; // [xsp+48h] [xbp-98h]
  char *v27; // [xsp+50h] [xbp-90h]
  unsigned int v28; // [xsp+5Ch] [xbp-84h]
  _QWORD v29[2]; // [xsp+60h] [xbp-80h] BYREF
  __int64 v30; // [xsp+70h] [xbp-70h] BYREF
  _QWORD v31[2]; // [xsp+78h] [xbp-68h] BYREF
  __int64 v32; // [xsp+88h] [xbp-58h] BYREF

  flags = self->flags;
  v30 = 0;
  if ( self->pendingDatagram )
  {
    result = 0;
    self->lastError = 35;
    return result;
  }
  v13 = 0;
  v14 = 8;
  if ( (flags & 0x400) == 0 )
    v14 = 16;
  if ( (flags & 0x10) == 0 )
    v14 = 0;
  if ( (flags & 0x40) != 0 )
    v15 = v14 + 13;
  else
    v15 = v14;
  v23 = v15;
  v24 = a4;
  v27 = (char *)self + v15;
  p_address = &self->super.super._address;
  v28 = a6;
  v22 = a3;
LABEL_12:
  v16 = (char *)a3 + v13;
  v25 = v13;
  v17 = a4 - v13;
  while ( 1 )
  {
    v31[0] = v16;
    v31[1] = v17;
    v32 = 0;
    if ( (a6 & 0x80000000) == 0 )
    {
      result = ngtcp2_conn_writev_stream_versioned(
                 self->conn,
                 0,
                 1,
                 &v30,
                 v27 + 280,
                 self->mtu,
                 &v32,
                 v28,
                 a5,
                 v31,
                 1,
                 a7);
      v18 = v32;
      v19 = v32;
      if ( v32 < 1 )
      {
LABEL_19:
        if ( !result )
          return result;
        goto LABEL_20;
      }
LABEL_18:
      p_address[28] = (NSMutableData *)((char *)p_address[28] + v18);
      v18 = v19;
      goto LABEL_19;
    }
    a5 = self->lastDatagramID + 1;
    result = ngtcp2_conn_writev_datagram_versioned(
               self->conn,
               0,
               1,
               &v30,
               v27 + 280,
               self->mtu,
               &v32,
               v28,
               a5,
               v31,
               1,
               a7);
    v19 = v32;
    if ( v32 )
    {
      self->lastDatagramID = a5;
      v18 = 1;
      goto LABEL_18;
    }
    v18 = 0;
    if ( !result )
      return result;
LABEL_20:
    if ( result >= 1 )
      break;
    if ( result != -230 )
    {
      self->lastError = result;
      return result;
    }
    if ( (a6 & 0x80000000) == 0 )
    {
      a4 = v24;
      v13 = v18 + v25;
      if ( v18 + v25 == v24 )
      {
        v28 &= ~1u;
        a5 = -1;
        v13 = v24;
        a3 = v22;
      }
      else
      {
        v20 = v28;
        if ( v13 + self->mtu >= v24 )
          v20 = v28 & 0xFFFFFFFE;
        v28 = v20;
        a3 = v22;
      }
      goto LABEL_12;
    }
  }
  v29[0] = self->buf;
  v29[1] = result + v23;
  -[DLWHysteriaSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v29, 1, (unsigned __int8)v30);
  v21 = v24;
  if ( !v32 )
    v21 = 0;
  if ( (a6 & 0x80000000) != 0 )
    return v21;
  else
    return (v32 & ~(v32 >> 63)) + v25;
}