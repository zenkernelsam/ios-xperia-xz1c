// -[DLWChainTransport completeCurrentRead] @ 0x10002c914
void __cdecl -[DLWChainTransport completeCurrentRead](DLWChainTransport *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport resultDataForCurrentRead](self, "resultDataForCurrentRead"));
  -[DLWChainTransport completeCurrentReadWithResult:](self, "completeCurrentReadWithResult:", v3);
  objc_release(v3);
}
