// -[DLWCert haveCerts] @ 0x10018fe5c
bool __cdecl -[DLWCert haveCerts](DLWCert *self, SEL a2)
{
  id v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWCert certs](self, "certs"));
  v3 = objc_msgSend(v2, "count") != 0;
  objc_release(v2);
  return v3;
}
