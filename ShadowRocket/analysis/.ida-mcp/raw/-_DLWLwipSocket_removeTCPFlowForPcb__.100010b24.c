// -[DLWLwipSocket removeTCPFlowForPcb:] @ 0x100010b24
void __cdecl -[DLWLwipSocket removeTCPFlowForPcb:](DLWLwipSocket *self, SEL a2, tcp_pcb *a3)
{
  __int64 v5; // x5
  __int64 v6; // x6
  ip_addr *p_var1; // x1
  __int64 v8; // x0
  __int64 v9; // x2
  tcp_pcb *v10; // x3
  __int64 v11; // x4
  DLWLwipContext *context; // x0
  __int128 v13; // [xsp+0h] [xbp-40h] BYREF
  __int64 v14; // [xsp+10h] [xbp-30h]
  __int128 v15; // [xsp+18h] [xbp-28h] BYREF
  __int64 v16; // [xsp+28h] [xbp-18h]

  if ( a3 && -[DLWLwipContext isTCPFlowTrackingEnabled](self->context, "isTCPFlowTrackingEnabled") )
  {
    v15 = 0u;
    v16 = 0;
    v5 = bswap32(a3->var12) >> 16;
    v6 = bswap32(a3->var11) >> 16;
    if ( a3->var0.type )
    {
      if ( a3->var0.type != 6 || a3->var1.type != 6 )
        goto LABEL_10;
      p_var1 = &a3->var1;
      v8 = 6;
      v9 = 16;
      v10 = a3;
      v11 = 16;
    }
    else
    {
      if ( a3->var1.type )
      {
LABEL_10:
        context = self->context;
        v13 = v15;
        v14 = v16;
        -[DLWLwipContext removeTCPFlowForKey:](context, "removeTCPFlowForKey:", &v13);
        return;
      }
      p_var1 = &a3->var1;
      v8 = 4;
      v9 = 4;
      v10 = a3;
      v11 = 4;
    }
    sub_1001A9BFC(&v15, v8, p_var1, v9, v10, v11, v5, v6);
    goto LABEL_10;
  }
}
