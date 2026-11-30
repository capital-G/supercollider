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

	*ar {|func, trigger|
		var counter = allFunctions.size;
		allFunctions = allFunctions.add(func);
		^this.multiNew('audio', counter, trigger);
	}

	*prCallFunc {|num ...args|
		^allFunctions[num].(*args);
	}
}
