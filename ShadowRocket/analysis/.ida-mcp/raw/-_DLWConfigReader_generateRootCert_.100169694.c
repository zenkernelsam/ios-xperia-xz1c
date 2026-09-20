// -[DLWConfigReader generateRootCert] @ 0x100169694
id __cdecl -[DLWConfigReader generateRootCert](DLWConfigReader *self, SEL a2)
{
  return -[DLWConfigReader generateRootCertWithPassphrase:](
           self,
           "generateRootCertWithPassphrase:",
           CFSTR("Shadowrocket"));
}
