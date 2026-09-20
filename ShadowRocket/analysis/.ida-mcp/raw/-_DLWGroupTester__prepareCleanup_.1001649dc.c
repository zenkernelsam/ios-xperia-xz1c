// -[DLWGroupTester _prepareCleanup] @ 0x1001649dc
id __cdecl -[DLWGroupTester _prepareCleanup](DLWGroupTester *self, SEL a2)
{
  DLWGroupTester *v3; // x20
  id v4; // x0

  if ( (-[DLWGroupTester flags](self, "flags") & 1) != 0 )
  {
    v4 = 0;
  }
  else
  {
    -[DLWGroupTester setFlags:](self, "setFlags:", (unsigned int)-[DLWGroupTester flags](self, "flags") | 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester closingSelfRetain](self, "closingSelfRetain"));
    objc_release(v3);
    if ( !v3 )
      -[DLWGroupTester setClosingSelfRetain:](self, "setClosingSelfRetain:", self);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _prepareCancelTestingSession](self, "_prepareCancelTestingSession"));
  }
  return objc_autoreleaseReturnValue(v4);
}
