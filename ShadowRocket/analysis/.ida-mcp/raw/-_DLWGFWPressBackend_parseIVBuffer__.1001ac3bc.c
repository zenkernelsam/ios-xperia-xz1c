// -[DLWGFWPressBackend parseIVBuffer:] @ 0x1001ac3bc size=0xc8
int __cdecl -[DLWGFWPressBackend parseIVBuffer:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  unsigned __int64 v5; // x2

  -[DLWBackend setFlags:](self, "setFlags:", 5);
  if ( self->packet && a3->var2 >= 0x10 )
  {
    *(_OWORD *)self->decryptor->var11 = *(_OWORD *)a3->var4;
    v5 = a3->var2 - 16;
    a3->var2 = v5;
    memmove(a3->var4, a3->var4 + 16, v5);
    self->packet->var1 -= 16;
    sub_1001B1708(self->decryptor);
    -[DLWBackend setFlags:](self, "setFlags:", 6);
    return -[DLWGFWPressBackend parseBuffer:](self, "parseBuffer:", a3);
  }
  else
  {
    -[DLWGFWPressBackend storeBuffer:](self, "storeBuffer:", a3);
    return 0;
  }
}