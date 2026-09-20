// -[DLWRuleManager generateLeafCertWithHostname:] @ 0x100169fe0
id __cdecl -[DLWRuleManager generateLeafCertWithHostname:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x21
  DLWMitmItem *v6; // x22
  id v7; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager subjectNameWithHostname:](self, "subjectNameWithHostname:", v4));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitm](self, "mitm"));
  v7 = objc_retainAutoreleasedReturnValue(
         -[DLWRuleManager generateLeafCertWithHostname:subjectName:mitm:](
           self,
           "generateLeafCertWithHostname:subjectName:mitm:",
           v4,
           v5,
           v6));
  objc_release(v4);
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
