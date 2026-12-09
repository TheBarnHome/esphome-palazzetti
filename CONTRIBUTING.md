# Contributing

This pre-alpha project accepts documentation, test and read-only transport work. Do not add a control entity, raw write, maintenance write, startup restoration or automatic retry without the central command-arbiter review and explicit model/hardware evidence.

## Before a pull request

1. Keep code, comments and documentation in English.
2. Add a focused test for changed behaviour and run `python -m pytest -q`.
3. Validate or compile every affected example. State the exact command and result.
4. Do not describe compilation, simulated frames or passive protocol analysis as hardware validation.
5. Do not copy code, captures, assets or schematics from sources without a documented license/provenance decision.

## Hardware evidence

Hardware work requires prior explicit authorization. Use the [hardware-validation issue form](.github/ISSUE_TEMPLATE/hardware-validation.yml) to record the exact commit, board, measured result and logs; keep private appliance logs and credentials out of the public repository.

## Security and appliance safety

Never expose generic memory access, parameter writes, hidden parameter writes or generic unauthenticated controls. The dashboard's HTTP auth is optional for deployments on an isolated local network; document that choice and keep its fixed allowlist, same-origin guard and appliance-side safety checks. A stove controller remains the safety authority; this project must not bypass it.
