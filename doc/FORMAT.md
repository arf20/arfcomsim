# Economic Information Exchange Format (EIEF)

 - Tables are CSV
 - IDs are positional line number
 - Names are any ASCII string not containing ',' or non-printable or whitespace chars

## Product Description Table (PDT)

```
pname,unit_short
```

 - pname: product name
 - unit: unit short name

## Input-Output Table (IOT)

Absolute inputs and outputs of each industry

```
direct_labour,{(pid$qty);(pid$qty)},output_gross,output_net,labour_content
```

 - direct_labour: direct labour input in people-week
 - {...}: inter-industrial input list
   - (...): inter-industrial resource input
     - pid: product id
     - qty: quantity in product unit
 - output_gross: gross output (all output produced)
 - output_net: net output (all final output not used by other industries)
 - labour_content: total calculated labour content of output in labour unit per output product unit

## Technical Coefficient Table (TCT)

Resources consumed to produce one output unit of each industry

```
(pid$qty),(pid$qty)
```

 - list
   - (...): coefficient
     - pid: product id
     - qty: quantity consumed per output unit

