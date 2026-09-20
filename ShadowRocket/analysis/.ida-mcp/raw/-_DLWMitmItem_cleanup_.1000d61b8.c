// -[DLWMitmItem cleanup] @ 0x1000d61b8
void __cdecl -[DLWMitmItem cleanup](DLWMitmItem *self, SEL a2)
{
  evp_pkey_st *pkey; // x0
  x509_st *cert; // x0

  pkey = self->pkey;
  if ( pkey )
  {
    sub_1002CA1D0(pkey);
    self->pkey = 0;
  }
  cert = self->cert;
  if ( cert )
  {
    sub_10030A26C(cert);
    self->cert = 0;
  }
}
