// -[DLWCert getIssuerNameForCertificate:] @ 0x100190304
id __cdecl -[DLWCert getIssuerNameForCertificate:](DLWCert *self, SEL a2, x509_st *a3)
{
  if ( a3 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWCert getStringFromX509Name:](self, "getStringFromX509Name:", sub_1002FF844(a3, a2))));
  else
    return objc_autoreleaseReturnValue(&stru_100735290);
}
