// -[DLWGFWPressBackend storeBuffer:] @ 0x1001ac140 size=0x5c
void __cdecl -[DLWGFWPressBackend storeBuffer:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  wa_gfw_press_packet_s *packet; // x8
  unsigned __int64 var2; // x2

  packet = self->packet;
  if ( packet )
  {
    var2 = a3->var2;
    if ( var2 )
    {
      if ( packet->var3.var3 )
        sub_1000C16F4(&packet->var3, a3);
      else
        sub_1000C1680(&packet->var3, a3->var4, var2);
      a3->var2 = 0;
    }
  }
}