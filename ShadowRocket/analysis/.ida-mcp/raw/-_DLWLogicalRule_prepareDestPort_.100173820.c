// -[DLWLogicalRule prepareDestPort] @ 0x100173820
void __cdecl -[DLWLogicalRule prepareDestPort](DLWLogicalRule *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
  -[DLWLogicalRule parseIndexSet:](self, "parseIndexSet:", v3);
  objc_release(v3);
}
