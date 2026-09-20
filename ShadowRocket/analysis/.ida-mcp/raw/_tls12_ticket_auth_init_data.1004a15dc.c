// _tls12_ticket_auth_init_data @ 0x1004a15dc
void *tls12_ticket_auth_init_data()
{
  void *v0; // x19

  v0 = malloc(0x20u);
  arc4random_buf(v0, 0x20u);
  return v0;
}
