// _auth_simple_init_data @ 0x10049b568
char *auth_simple_init_data()
{
  char *v0; // x19

  v0 = (char *)malloc(0xCu);
  arc4random_buf(v0, 8u);
  arc4random_buf(v0 + 8, 4u);
  *((_DWORD *)v0 + 2) &= 0xFFFFFFu;
  return v0;
}
