# Economic Information Exchange Format (EIEF)

 - Tables are CSV
 - IDs are 32 bit unsigned
 - Names are any ASCII string not containing ',' or non-printable or whitespace chars

## Product Description Table (PDT)

```
pid,pname,unit_short
```

 - pid: product id
 - pname: product name
 - unit: unit short name

## Input-Output Table (IOT)

```
iid,output_pid,direct_labour,{(pid$qty);(pid$qty)},output_gross,output_net,labour_content
```

 - iid: industry id
 - output_pid: output product id
 - direct_labour: direct labour input in labour unit
 - {...}: inter-industrial input list
   - (...): inter-industrial resource input
     - pid: product id
     - qty: quantity in product unit
 - output_gross: gross output (all output produced)
 - output_net: net output (all final output not used by other industries)
 - labour_content: total calculated labour content of output in labour unit per output product unit


