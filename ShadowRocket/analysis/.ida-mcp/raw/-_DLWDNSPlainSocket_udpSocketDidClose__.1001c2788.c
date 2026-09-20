// -[DLWDNSPlainSocket udpSocketDidClose:] @ 0x1001c2788 size=0x38
void __cdecl -[DLWDNSPlainSocket udpSocketDidClose:](DLWDNSPlainSocket *self, SEL a2, id a3)
{
  DLWDNSSocketDelegate *v4; // x20

  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate", a3));
  -[DLWDNSSocketDelegate dnsSocketDidClose:](v4, "dnsSocketDidClose:", self);
  objc_release(v4);
}