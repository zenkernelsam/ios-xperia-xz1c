// -[DLWServer supportsBackendTLS] @ 0x100067ea8
bool __cdecl -[DLWServer supportsBackendTLS](DLWServer *self, SEL a2)
{
  if ( -[DLWServer supportsSelfTLS](self, "supportsSelfTLS") )
    return 1;
  else
    return -[DLWServer supportsPluginTLS](self, "supportsPluginTLS");
}
