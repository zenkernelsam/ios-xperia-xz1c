// -[DLWCert getSubjectNameForCertificate:] @ 0x10019034c
id __cdecl -[DLWCert getSubjectNameForCertificate:](DLWCert *self, SEL a2, x509_st *a3)
{
  if ( a3 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWCert getStringFromX509Name:](self, "getStringFromX509Name:", sub_1002FF85C(a3))));
  else
    return objc_autoreleaseReturnValue(0);
}
