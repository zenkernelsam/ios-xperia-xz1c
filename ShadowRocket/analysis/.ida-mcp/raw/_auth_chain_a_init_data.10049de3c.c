// _auth_chain_a_init_data @ 0x10049de3c
char *auth_chain_a_init_data()
{
  char *v0; // x19

  v0 = (char *)malloc(8u);
  arc4random_buf(v0, 4u);
  arc4random_buf(v0 + 4, 4u);
  *((_DWORD *)v0 + 1) &= 0xFFFFFFu;
  return v0;
}
