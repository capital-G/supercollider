Bridge : UGen {
	classvar <>allFunctions;

	*initClass {
		allFunctions = [];
	}

	*start {
		_BridgeStart
		^this.primitiveFailed
	}

	*shutdown {
		_BridgeShutdown
		^this.primitiveFailed
	}

	*ar {|func, trigger ...args|
		var counter = allFunctions.size;
		allFunctions = allFunctions.add(func);
		^this.multiNew('audio', counter, trigger, args.size, *args);
	}

	*prCallFunc {|num ...args|
		^allFunctions[num].(*args);
	}
}
