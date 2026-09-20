// -[DLWConfigReader generateRootCertWithPassphrase:] @ 0x100169654
id __cdecl -[DLWConfigReader generateRootCertWithPassphrase:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x20

  v4 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader generateP12RootCertWithPassphrase:](self, "generateP12RootCertWithPassphrase:", a3));
  if ( v4 )
    -[DLWConfigReader saveMITMWithCert:](self, "saveMITMWithCert:", v4);
  return objc_autoreleaseReturnValue(v4);
}
