// -[DLWSSHSession setIdentityFile:] @ 0x1000e914c size=0x14
void __cdecl -[DLWSSHSession setIdentityFile:](DLWSSHSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_identityFile, a3);
}