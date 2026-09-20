// -[DLWGFWPressBackend parseNoiseBuffer:] @ 0x1001ac5f4 size=0xa0
int __cdecl -[DLWGFWPressBackend parseNoiseBuffer:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  DLWGFWPressBackend *v4; // x20
  wa_gfw_press_packet_s *packet; // x8
  __int64 v6; // x9
  unsigned __int64 var2; // x10
  __int64 v8; // x2

  v4 = self;
  packet = self->packet;
  if ( packet && (v6 = packet->var2, (_DWORD)v6) )
  {
    var2 = a3->var2;
    if ( (int)v6 <= (int)var2 )
    {
      a3->var2 = var2 - v6;
      if ( var2 != v6 )
      {
        memmove(a3->var4, &a3->var4[v6], var2 - v6);
        packet = v4->packet;
      }
      packet->var2 = 0;
      v8 = 8;
    }
    else
    {
      packet->var2 = v6 - var2;
      a3->var2 = 0;
      v8 = 7;
    }
    self = v4;
  }
  else
  {
    v8 = 8;
  }
  -[DLWBackend setFlags:](self, "setFlags:", v8);
  return -[DLWGFWPressBackend parseBuffer:](v4, "parseBuffer:", a3);
}