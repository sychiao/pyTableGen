# LLVM TableGen API inventory

Public method names declared in Record.h and SetTheory.h, grouped across overloads. See [audit scope and reproduction](../tools/audit.md).

| Class | Method | LLVM | Python | Test name reference |
|---|---|---|---|---|
| AnonymousNameInit | classof | both | excluded | yes |
| AnonymousNameInit | get | both | excluded | yes |
| AnonymousNameInit | getAsString | both | gap | yes |
| AnonymousNameInit | getBit | both (changed) | gap | yes |
| AnonymousNameInit | getNameInit | both (changed) | gap | — |
| AnonymousNameInit | getValue | both | gap | yes |
| AnonymousNameInit | resolveReferences | both (changed) | excluded | — |
| ArgumentInit | Profile | both | excluded | — |
| ArgumentInit | classof | both | excluded | yes |
| ArgumentInit | cloneWithValue | both (changed) | excluded | — |
| ArgumentInit | convertInitializerTo | both (changed) | excluded | — |
| ArgumentInit | get | both (changed) | excluded | yes |
| ArgumentInit | getAsString | both | gap | yes |
| ArgumentInit | getBit | both (changed) | gap | yes |
| ArgumentInit | getCastTo | both (changed) | excluded | — |
| ArgumentInit | getIndex | both | gap | — |
| ArgumentInit | getName | both (changed) | gap | yes |
| ArgumentInit | getRecordKeeper | both | gap | yes |
| ArgumentInit | getValue | both (changed) | gap | yes |
| ArgumentInit | isComplete | both | gap | yes |
| ArgumentInit | isConcrete | both | gap | yes |
| ArgumentInit | isNamed | both | gap | — |
| ArgumentInit | isPositional | both | gap | — |
| ArgumentInit | resolveReferences | both (changed) | excluded | — |
| BinOpInit | CompareInit | both (changed) | excluded | — |
| BinOpInit | Fold | both (changed) | excluded | — |
| BinOpInit | Profile | both | excluded | — |
| BinOpInit | classof | both | present | yes |
| BinOpInit | clone | 17 | excluded | — |
| BinOpInit | get | both (changed) | excluded | yes |
| BinOpInit | getAsString | both | present | yes |
| BinOpInit | getLHS | both (changed) | present | yes |
| BinOpInit | getListConcat | both (changed) | excluded | — |
| BinOpInit | getNumOperands | 17 | present | yes |
| BinOpInit | getOpcode | both | present | yes |
| BinOpInit | getOperand | 17 | gap | yes |
| BinOpInit | getRHS | both (changed) | present | yes |
| BinOpInit | getStrConcat | both (changed) | excluded | — |
| BinOpInit | resolveReferences | both (changed) | excluded | — |
| BitInit | classof | both | present | yes |
| BitInit | convertInitializerTo | both (changed) | excluded | — |
| BitInit | get | both | excluded | yes |
| BitInit | getAsString | both | present | yes |
| BitInit | getBit | both (changed) | present | yes |
| BitInit | getValue | both | present | yes |
| BitInit | isConcrete | both | present | yes |
| BitRecTy | classof | both | excluded | yes |
| BitRecTy | get | both (changed) | excluded | yes |
| BitRecTy | getAsString | both | present | yes |
| BitRecTy | typeIsConvertibleTo | both | present | yes |
| BitsInit | Profile | both | excluded | — |
| BitsInit | allInComplete | both | present | yes |
| BitsInit | classof | both | present | yes |
| BitsInit | convertInitializerBitRange | both (changed) | excluded | — |
| BitsInit | convertInitializerTo | both (changed) | excluded | — |
| BitsInit | convertInitializerToInt | 21 | excluded | — |
| BitsInit | get | both (changed) | excluded | yes |
| BitsInit | getAsString | both | present | yes |
| BitsInit | getBit | both (changed) | present | yes |
| BitsInit | getBits | 21 | gap | — |
| BitsInit | getNumBits | both | present | yes |
| BitsInit | isComplete | both | present | yes |
| BitsInit | isConcrete | both | present | yes |
| BitsInit | resolveReferences | both (changed) | excluded | — |
| BitsRecTy | classof | both | excluded | yes |
| BitsRecTy | get | both (changed) | excluded | yes |
| BitsRecTy | getAsString | both | present | yes |
| BitsRecTy | getNumBits | both | present | yes |
| BitsRecTy | typeIsConvertibleTo | both | present | yes |
| CondOpInit | Fold | both (changed) | excluded | — |
| CondOpInit | Profile | both | excluded | — |
| CondOpInit | arg_begin | both | excluded | — |
| CondOpInit | arg_end | both | excluded | — |
| CondOpInit | case_empty | both | gap | — |
| CondOpInit | case_size | both | gap | — |
| CondOpInit | classof | both | excluded | yes |
| CondOpInit | get | both (changed) | excluded | yes |
| CondOpInit | getAsString | both | gap | yes |
| CondOpInit | getBit | both (changed) | gap | yes |
| CondOpInit | getCond | both (changed) | gap | — |
| CondOpInit | getCondAndVals | 21 | gap | — |
| CondOpInit | getConds | both (changed) | gap | — |
| CondOpInit | getNumConds | both | gap | — |
| CondOpInit | getVal | both (changed) | gap | — |
| CondOpInit | getValType | both (changed) | gap | — |
| CondOpInit | getVals | both (changed) | gap | — |
| CondOpInit | isComplete | both | gap | yes |
| CondOpInit | isConcrete | both | gap | yes |
| CondOpInit | name_begin | both | excluded | — |
| CondOpInit | name_end | both | excluded | — |
| CondOpInit | resolveReferences | both (changed) | excluded | — |
| CondOpInit | val_empty | both | gap | — |
| CondOpInit | val_size | both | gap | — |
| DagInit | Profile | both | excluded | — |
| DagInit | arg_begin | both | excluded | — |
| DagInit | arg_empty | both | gap | — |
| DagInit | arg_end | both | excluded | — |
| DagInit | arg_size | both | gap | — |
| DagInit | classof | both | present | yes |
| DagInit | get | both (changed) | excluded | yes |
| DagInit | getArg | both (changed) | present | yes |
| DagInit | getArgAndNames | 21 | gap | — |
| DagInit | getArgName | both (changed) | present | — |
| DagInit | getArgNameStr | both | gap | — |
| DagInit | getArgNames | both (changed) | present | — |
| DagInit | getArgNo | both | gap | — |
| DagInit | getArgs | both (changed) | present | — |
| DagInit | getAsString | both | present | yes |
| DagInit | getBit | both (changed) | present | yes |
| DagInit | getName | both (changed) | present | yes |
| DagInit | getNameStr | both | present | — |
| DagInit | getNumArgs | both | present | yes |
| DagInit | getOperator | both (changed) | present | yes |
| DagInit | getOperatorAsDef | both (changed) | gap | — |
| DagInit | isConcrete | both | present | yes |
| DagInit | name_begin | both | excluded | — |
| DagInit | name_empty | 17 | gap | — |
| DagInit | name_end | both | excluded | — |
| DagInit | name_size | 17 | gap | — |
| DagInit | resolveReferences | both (changed) | excluded | — |
| DagRecTy | classof | both | excluded | yes |
| DagRecTy | get | both (changed) | excluded | yes |
| DagRecTy | getAsString | both | present | yes |
| DefInit | classof | both | present | yes |
| DefInit | convertInitializerTo | both (changed) | excluded | — |
| DefInit | get | 17 | excluded | yes |
| DefInit | getAsString | both | present | yes |
| DefInit | getBit | both (changed) | present | yes |
| DefInit | getDef | both (changed) | present | yes |
| DefInit | getFieldType | both (changed) | gap | — |
| DefInit | isConcrete | both | present | yes |
| ExistsOpInit | Fold | both (changed) | excluded | — |
| ExistsOpInit | Profile | both | excluded | — |
| ExistsOpInit | classof | both | excluded | yes |
| ExistsOpInit | get | both (changed) | excluded | yes |
| ExistsOpInit | getAsString | both | gap | yes |
| ExistsOpInit | getBit | both (changed) | gap | yes |
| ExistsOpInit | isComplete | both | gap | yes |
| ExistsOpInit | resolveReferences | both (changed) | excluded | — |
| FieldInit | Fold | both (changed) | excluded | — |
| FieldInit | classof | both | excluded | yes |
| FieldInit | get | both (changed) | excluded | yes |
| FieldInit | getAsString | both | gap | yes |
| FieldInit | getBit | both (changed) | gap | yes |
| FieldInit | getFieldName | both (changed) | gap | — |
| FieldInit | getRecord | both (changed) | gap | — |
| FieldInit | isConcrete | both | gap | yes |
| FieldInit | resolveReferences | both (changed) | excluded | — |
| FoldOpInit | Fold | both (changed) | excluded | — |
| FoldOpInit | Profile | both | excluded | — |
| FoldOpInit | classof | both | excluded | yes |
| FoldOpInit | get | both (changed) | excluded | yes |
| FoldOpInit | getAsString | both | gap | yes |
| FoldOpInit | getBit | both (changed) | gap | yes |
| FoldOpInit | isComplete | both | gap | yes |
| FoldOpInit | resolveReferences | both (changed) | excluded | — |
| Init | convertInitializerBitRange | both (changed) | excluded | — |
| Init | convertInitializerTo | both (changed) | excluded | — |
| Init | dump | both | excluded | — |
| Init | getAsString | both | present | yes |
| Init | getAsUnquotedString | both | gap | — |
| Init | getBit | both (changed) | present | yes |
| Init | getCastTo | both (changed) | excluded | — |
| Init | getFieldType | both (changed) | gap | — |
| Init | getKind | both | present | — |
| Init | getRecordKeeper | both | gap | yes |
| Init | isComplete | both | gap | yes |
| Init | isConcrete | both | present | yes |
| Init | print | both | excluded | — |
| Init | resolveReferences | both (changed) | excluded | — |
| InstancesOpInit | Fold | 21 | excluded | — |
| InstancesOpInit | Profile | 21 | excluded | — |
| InstancesOpInit | classof | 21 | excluded | yes |
| InstancesOpInit | get | 21 | excluded | yes |
| InstancesOpInit | getAsString | 21 | gap | yes |
| InstancesOpInit | getBit | 21 | gap | yes |
| InstancesOpInit | isComplete | 21 | gap | yes |
| InstancesOpInit | resolveReferences | 21 | excluded | — |
| IntInit | classof | both | present | yes |
| IntInit | convertInitializerBitRange | both (changed) | excluded | — |
| IntInit | convertInitializerTo | both (changed) | excluded | — |
| IntInit | get | both | present | yes |
| IntInit | getAsString | both | present | yes |
| IntInit | getBit | both (changed) | present | yes |
| IntInit | getValue | both | present | yes |
| IntInit | isConcrete | both | present | yes |
| IntRecTy | classof | both | excluded | yes |
| IntRecTy | get | both (changed) | excluded | yes |
| IntRecTy | getAsString | both | present | yes |
| IntRecTy | typeIsConvertibleTo | both | present | yes |
| IsAOpInit | Fold | both (changed) | excluded | — |
| IsAOpInit | Profile | both | excluded | — |
| IsAOpInit | classof | both | excluded | yes |
| IsAOpInit | get | both (changed) | excluded | yes |
| IsAOpInit | getAsString | both | gap | yes |
| IsAOpInit | getBit | both (changed) | gap | yes |
| IsAOpInit | isComplete | both | gap | yes |
| IsAOpInit | resolveReferences | both (changed) | excluded | — |
| ListInit | Profile | both | excluded | — |
| ListInit | begin | both | excluded | — |
| ListInit | classof | both | present | yes |
| ListInit | convertInitializerTo | both (changed) | excluded | — |
| ListInit | empty | both | present | yes |
| ListInit | end | both | excluded | — |
| ListInit | get | both (changed) | excluded | yes |
| ListInit | getAsString | both | present | yes |
| ListInit | getBit | both (changed) | present | yes |
| ListInit | getElement | both (changed) | present | yes |
| ListInit | getElementAsRecord | both (changed) | present | yes |
| ListInit | getElementType | both (changed) | present | yes |
| ListInit | getElements | 21 | gap | — |
| ListInit | getValues | both (changed) | present | yes |
| ListInit | isComplete | both | present | yes |
| ListInit | isConcrete | both | present | yes |
| ListInit | resolveReferences | both (changed) | excluded | — |
| ListInit | size | both | present | yes |
| ListRecTy | classof | both | excluded | yes |
| ListRecTy | get | both (changed) | excluded | yes |
| ListRecTy | getAsString | both | present | yes |
| ListRecTy | getElementType | both (changed) | present | yes |
| ListRecTy | typeIsA | both | present | yes |
| ListRecTy | typeIsConvertibleTo | both | present | yes |
| OpInit | classof | both | present | yes |
| OpInit | clone | 17 | excluded | — |
| OpInit | getBit | both (changed) | present | yes |
| OpInit | getNumOperands | 17 | present | yes |
| OpInit | getOperand | 17 | gap | yes |
| RecTy | dump | both | excluded | — |
| RecTy | getAsString | both | present | yes |
| RecTy | getListTy | both (changed) | gap | — |
| RecTy | getRecTyKind | both | present | yes |
| RecTy | getRecordKeeper | both | present | yes |
| RecTy | print | both | excluded | — |
| RecTy | typeIsA | both | present | yes |
| RecTy | typeIsConvertibleTo | both | present | yes |
| Record | addAssertion | both (changed) | excluded | — |
| Record | addDirectSuperClass | 21 | excluded | — |
| Record | addDump | 21 | excluded | — |
| Record | addSuperClass | 17 | excluded | — |
| Record | addTemplateArg | both (changed) | excluded | — |
| Record | addValue | both | excluded | — |
| Record | appendAssertions | both | excluded | — |
| Record | appendDumps | 21 | excluded | — |
| Record | appendLoc | both | excluded | — |
| Record | appendReferenceLoc | both (changed) | excluded | — |
| Record | checkRecordAssertions | both | excluded | — |
| Record | checkUnusedTemplateArgs | both | excluded | — |
| Record | dump | both | excluded | — |
| Record | emitRecordDumps | 21 | excluded | — |
| Record | getAssertions | both | present | yes |
| Record | getDefInit | both (changed) | present | yes |
| Record | getDirectSuperClasses | both (changed) | present | yes |
| Record | getDumps | 21 | present | yes |
| Record | getFieldLoc | both | present | yes |
| Record | getForwardDeclarationLocs | both | present | yes |
| Record | getID | both | present | — |
| Record | getLoc | both | present | yes |
| Record | getName | both | present | yes |
| Record | getNameInit | both (changed) | present | — |
| Record | getNameInitAsString | both | present | — |
| Record | getNewUID | both | excluded | — |
| Record | getRecords | both | present | yes |
| Record | getReferenceLocs | both | present | — |
| Record | getSuperClasses | both (changed) | present | yes |
| Record | getTemplateArgs | both (changed) | present | yes |
| Record | getType | both (changed) | present | yes |
| Record | getValue | both | present | yes |
| Record | getValueAsBit | both | present | yes |
| Record | getValueAsBitOrUnset | both | present | yes |
| Record | getValueAsBitsInit | both (changed) | present | yes |
| Record | getValueAsDag | both (changed) | present | yes |
| Record | getValueAsDef | both (changed) | present | yes |
| Record | getValueAsInt | both | present | yes |
| Record | getValueAsListInit | both (changed) | present | yes |
| Record | getValueAsListOfDefs | both (changed) | present | yes |
| Record | getValueAsListOfInts | both | present | yes |
| Record | getValueAsListOfStrings | both | present | yes |
| Record | getValueAsOptionalDef | both (changed) | present | yes |
| Record | getValueAsOptionalString | both | present | yes |
| Record | getValueAsString | both | present | yes |
| Record | getValueInit | both (changed) | present | yes |
| Record | getValues | both | present | yes |
| Record | hasDirectSuperClass | both | present | yes |
| Record | isAnonymous | both | present | yes |
| Record | isClass | both | present | yes |
| Record | isMultiClass | 21 | present | — |
| Record | isSubClassOf | both | present | yes |
| Record | isTemplateArg | both (changed) | present | yes |
| Record | isValueUnset | both | present | — |
| Record | removeValue | both (changed) | excluded | — |
| Record | resolveReferences | both (changed) | excluded | — |
| Record | setName | both (changed) | excluded | — |
| Record | updateClassLoc | both | excluded | — |
| RecordKeeper | addClass | both | excluded | — |
| RecordKeeper | addDef | both | excluded | — |
| RecordKeeper | addExtraGlobal | both (changed) | excluded | — |
| RecordKeeper | dump | both | excluded | — |
| RecordKeeper | dumpAllocationStats | 21 | excluded | — |
| RecordKeeper | getAllDerivedDefinitions | both (changed) | present | yes |
| RecordKeeper | getAllDerivedDefinitionsIfDefined | both (changed) | present | yes |
| RecordKeeper | getClass | both (changed) | present | yes |
| RecordKeeper | getClasses | both | present | — |
| RecordKeeper | getDef | both (changed) | present | yes |
| RecordKeeper | getDefs | both | present | yes |
| RecordKeeper | getGlobal | both (changed) | present | yes |
| RecordKeeper | getGlobals | both | present | yes |
| RecordKeeper | getImpl | both | excluded | — |
| RecordKeeper | getInputFilename | both (changed) | present | yes |
| RecordKeeper | getNewAnonymousName | both (changed) | excluded | — |
| RecordKeeper | getTimer | 21 | excluded | — |
| RecordKeeper | saveInputFilename | both | excluded | — |
| RecordKeeper | startBackendTimer | 17 | excluded | — |
| RecordKeeper | startPhaseTiming | 17 | excluded | — |
| RecordKeeper | startTimer | 17 | excluded | — |
| RecordKeeper | stopBackendTimer | 17 | excluded | — |
| RecordKeeper | stopPhaseTiming | 17 | excluded | — |
| RecordKeeper | stopTimer | 17 | excluded | — |
| RecordRecTy | Profile | both | excluded | — |
| RecordRecTy | classes_begin | both | excluded | — |
| RecordRecTy | classes_end | both | excluded | — |
| RecordRecTy | classof | both | excluded | yes |
| RecordRecTy | get | both (changed) | excluded | yes |
| RecordRecTy | getAsString | both | present | yes |
| RecordRecTy | getClasses | both (changed) | present | — |
| RecordRecTy | isSubClassOf | both (changed) | present | yes |
| RecordRecTy | typeIsA | both | present | yes |
| RecordRecTy | typeIsConvertibleTo | both | present | yes |
| RecordVal | addReferenceLoc | both | excluded | — |
| RecordVal | dump | both | excluded | — |
| RecordVal | getLoc | both | present | yes |
| RecordVal | getName | both | present | yes |
| RecordVal | getNameInit | both (changed) | present | — |
| RecordVal | getNameInitAsString | both | present | — |
| RecordVal | getPrintType | both | present | — |
| RecordVal | getRecordKeeper | both | present | yes |
| RecordVal | getReferenceLocs | both | present | — |
| RecordVal | getType | both (changed) | present | yes |
| RecordVal | getValue | both (changed) | present | yes |
| RecordVal | isNonconcreteOK | both | present | — |
| RecordVal | isTemplateArg | both | present | yes |
| RecordVal | isUsed | both | present | yes |
| RecordVal | print | both | excluded | — |
| RecordVal | setUsed | both | excluded | — |
| RecordVal | setValue | both (changed) | excluded | — |
| SetTheory | addExpander | both | present | yes |
| SetTheory | addFieldExpander | both | present | yes |
| SetTheory | addOperator | both | excluded | — |
| SetTheory | evaluate | both (changed) | gap | — |
| SetTheory | expand | both (changed) | present | yes |
| StringInit | classof | both | present | yes |
| StringInit | convertInitializerTo | both (changed) | excluded | — |
| StringInit | determineFormat | both | gap | — |
| StringInit | get | both (changed) | excluded | yes |
| StringInit | getAsString | both | present | yes |
| StringInit | getAsUnquotedString | both | present | — |
| StringInit | getBit | both (changed) | present | yes |
| StringInit | getFormat | both | present | — |
| StringInit | getValue | both | present | yes |
| StringInit | hasCodeFormat | both | gap | — |
| StringInit | isConcrete | both | present | yes |
| StringRecTy | classof | both | excluded | yes |
| StringRecTy | get | both (changed) | excluded | yes |
| StringRecTy | getAsString | both | present | yes |
| StringRecTy | typeIsConvertibleTo | both | present | yes |
| TernOpInit | Fold | both (changed) | excluded | — |
| TernOpInit | Profile | both | excluded | — |
| TernOpInit | classof | both | present | yes |
| TernOpInit | clone | 17 | excluded | — |
| TernOpInit | get | both (changed) | excluded | yes |
| TernOpInit | getAsString | both | present | yes |
| TernOpInit | getLHS | both (changed) | present | yes |
| TernOpInit | getMHS | both (changed) | present | yes |
| TernOpInit | getNumOperands | 17 | present | yes |
| TernOpInit | getOpcode | both | present | yes |
| TernOpInit | getOperand | 17 | gap | yes |
| TernOpInit | getRHS | both (changed) | present | yes |
| TernOpInit | isComplete | both | gap | yes |
| TernOpInit | resolveReferences | both (changed) | excluded | — |
| TypedInit | classof | both | present | yes |
| TypedInit | convertInitializerBitRange | both (changed) | excluded | — |
| TypedInit | convertInitializerTo | both (changed) | excluded | — |
| TypedInit | getCastTo | both (changed) | excluded | — |
| TypedInit | getFieldType | both (changed) | gap | — |
| TypedInit | getRecordKeeper | both | gap | yes |
| TypedInit | getType | both (changed) | present | yes |
| UnOpInit | Fold | both (changed) | excluded | — |
| UnOpInit | Profile | both | excluded | — |
| UnOpInit | classof | both | present | yes |
| UnOpInit | clone | 17 | excluded | — |
| UnOpInit | get | both (changed) | excluded | yes |
| UnOpInit | getAsString | both | present | yes |
| UnOpInit | getNumOperands | 17 | present | yes |
| UnOpInit | getOpcode | both | present | yes |
| UnOpInit | getOperand | both (changed) | present | yes |
| UnOpInit | resolveReferences | both (changed) | excluded | — |
| UnsetInit | classof | both | excluded | yes |
| UnsetInit | convertInitializerTo | both (changed) | excluded | — |
| UnsetInit | get | both | excluded | yes |
| UnsetInit | getAsString | both | present | yes |
| UnsetInit | getBit | both (changed) | present | yes |
| UnsetInit | getCastTo | both (changed) | excluded | — |
| UnsetInit | getRecordKeeper | both | gap | yes |
| UnsetInit | isComplete | both | gap | yes |
| UnsetInit | isConcrete | both | present | yes |
| VarBitInit | classof | both | present | yes |
| VarBitInit | get | both (changed) | excluded | yes |
| VarBitInit | getAsString | both | present | yes |
| VarBitInit | getBit | both (changed) | present | yes |
| VarBitInit | getBitNum | both | present | yes |
| VarBitInit | getBitVar | both (changed) | present | yes |
| VarBitInit | resolveReferences | both (changed) | excluded | — |
| VarDefInit | Fold | both (changed) | excluded | — |
| VarDefInit | Profile | both | excluded | — |
| VarDefInit | args | both (changed) | gap | yes |
| VarDefInit | args_begin | both | excluded | — |
| VarDefInit | args_empty | both | gap | — |
| VarDefInit | args_end | both | excluded | — |
| VarDefInit | args_size | both | gap | — |
| VarDefInit | classof | both | excluded | yes |
| VarDefInit | get | both (changed) | excluded | yes |
| VarDefInit | getArg | both (changed) | gap | yes |
| VarDefInit | getAsString | both | gap | yes |
| VarDefInit | getBit | both (changed) | gap | yes |
| VarDefInit | resolveReferences | both (changed) | excluded | — |
| VarInit | classof | both | present | yes |
| VarInit | get | both (changed) | excluded | yes |
| VarInit | getAsString | both | present | yes |
| VarInit | getBit | both (changed) | present | yes |
| VarInit | getName | both | present | yes |
| VarInit | getNameInit | both (changed) | present | — |
| VarInit | getNameInitAsString | both | present | — |
| VarInit | resolveReferences | both (changed) | excluded | — |
