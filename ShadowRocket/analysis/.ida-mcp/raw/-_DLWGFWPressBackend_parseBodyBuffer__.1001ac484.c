// -[DLWGFWPressBackend parseBodyBuffer:] @ 0x1001ac484 size=0x170
int __cdecl -[DLWGFWPressBackend parseBodyBuffer:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  wa_gfw_press_packet_s *packet; // x8
  unsigned __int64 v6; // x23
  unsigned __int64 var1; // x9
  int v8; // w10
  NSMutableData *v10; // x21
  NSMutableData *v11; // x21
  unsigned __int64 var2; // x8

  -[DLWBackend setFlags:](self, "setFlags:", 3);
  packet = self->packet;
  if ( packet && (v6 = a3->var2) != 0 )
  {
    var1 = packet->var1;
    if ( v6 >= var1 )
    {
      v8 = 0;
      a3->var2 = var1;
    }
    else
    {
      v8 = var1 - v6;
    }
    packet->var1 = v8;
    sub_1001B1724(self->decryptor, a3);
    if ( self->packet->var0 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWGFWPressBackend waitingData](self, "waitingData"));
      objc_release(v10);
      if ( v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWGFWPressBackend waitingData](self, "waitingData"));
        -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", a3->var4, a3->var2);
      }
      else
      {
        v11 = objc_retainAutoreleasedReturnValue(
                +[NSMutableData dataWithBytes:length:](
                  &OBJC_CLASS___NSMutableData,
                  "dataWithBytes:length:",
                  a3->var4,
                  a3->var2));
        -[DLWGFWPressBackend setWaitingData:](self, "setWaitingData:", v11);
      }
      objc_release(v11);
    }
    var2 = a3->var2;
    if ( v6 > var2 )
    {
      memmove(a3->var4, &a3->var4[var2], v6 - var2);
      var2 = a3->var2;
    }
    a3->var2 = v6 - var2;
    if ( !self->packet->var1 )
      -[DLWBackend setFlags:](self, "setFlags:", 4);
    return -[DLWGFWPressBackend parseBuffer:](self, "parseBuffer:", a3);
  }
  else
  {
    -[DLWGFWPressBackend storeBuffer:](self, "storeBuffer:", a3);
    return 0;
  }
}