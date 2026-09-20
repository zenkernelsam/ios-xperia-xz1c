// -[DLWLogicalRule prepareIpAsn] @ 0x100172a44
void __cdecl -[DLWLogicalRule prepareIpAsn](DLWLogicalRule *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule parseResolved](self, "parseResolved"));
  -[DLWLogicalRule parseIndexSet:](self, "parseIndexSet:", v3);
  objc_release(v3);
}
