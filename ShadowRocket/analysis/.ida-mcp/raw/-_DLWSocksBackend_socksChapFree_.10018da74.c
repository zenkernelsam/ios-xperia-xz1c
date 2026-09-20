// -[DLWSocksBackend socksChapFree] @ 0x10018da74 size=0x50
void __cdecl -[DLWSocksBackend socksChapFree](DLWSocksBackend *self, SEL a2)
{
  $60B50E669C27C37957054DA22FEA3EF1 *chap; // x0

  chap = self->chap;
  if ( chap )
  {
    if ( chap->var4 )
    {
      free(chap->var4);
      self->chap->var4 = 0;
      chap = self->chap;
    }
    free(chap);
    self->chap = 0;
  }
}