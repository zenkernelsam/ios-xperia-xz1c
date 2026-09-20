// -[DLWMieruCipher .cxx_destruct] @ 0x1000c72f8
void __cdecl -[DLWMieruCipher .cxx_destruct](DLWMieruCipher *self, SEL a2)
{
  objc_storeStrong((id *)&self->_trafficPattern, 0);
  objc_storeStrong((id *)&self->_implicitNonce, 0);
  objc_storeStrong((id *)&self->_key, 0);
  objc_storeStrong((id *)&self->_userName, 0);
}
