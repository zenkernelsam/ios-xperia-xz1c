// -[DLWCert .cxx_destruct] @ 0x1001906f0
void __cdecl -[DLWCert .cxx_destruct](DLWCert *self, SEL a2)
{
  objc_storeStrong((id *)&self->_name, 0);
  objc_storeStrong((id *)&self->_openCerts, 0);
  objc_storeStrong((id *)&self->_secCerts, 0);
  objc_storeStrong((id *)&self->_creationDate, 0);
  objc_storeStrong((id *)&self->_expiryDate, 0);
  objc_storeStrong((id *)&self->_issuerName, 0);
  objc_storeStrong((id *)&self->_subject, 0);
}
