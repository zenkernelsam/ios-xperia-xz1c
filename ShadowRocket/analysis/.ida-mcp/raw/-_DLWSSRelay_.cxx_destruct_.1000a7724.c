// -[DLWSSRelay .cxx_destruct] @ 0x1000a7724
void __cdecl -[DLWSSRelay .cxx_destruct](DLWSSRelay *self, SEL a2)
{
  objc_storeStrong((id *)&self->endpoint, 0);
  objc_storeStrong((id *)&self->server, 0);
}
