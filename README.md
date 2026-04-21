# sc4-lot-network-scoring-test

A DLL Plugin for SimCity 4 that experiments with modifying the game's growable RCI network connection scoring.

The game uses the score value to sort the tract developer's lot candidates, with lots that have a lower score being given higher priority.

In the base game the commercial zone network scoring is not used due to a possible Maxis typo, which this DLL fixes.

The DLL also adds network scoring for streets, with a default weight of 0 to preserve base game behavior.
It appears likely Maxis intended to make residential zones favor streets and dirt roads to offset the existing bias
those zones have against road, one way road, avenue, and rail.
But this was never implemented in the final game, likely due to dirt roads being cut.
The DLL modifies the game to no longer count the number of dirt roads due to NAM having repurposed that network type.

The network scoring weights can be configured in _SC4LotNetworkScoringTest.ini_, see the comments in that file for details. 

## Download

The plugin can be downloaded from the Releases tab: https://github.com/0xC0000054/sc4-lot-network-scoring-test/releases

## System Requirements

* SimCity 4 version 641
* Windows 10 or later
* [Microsoft Visual C++ 2022 x86 Redistribute](https://aka.ms/vs/17/release/vc_redist.x86.exe)

The plugin may work on Windows 7 or later, but I do not have the ability to test that.

## Installation

1. Close SimCity 4.
2. Copy _SC4LotNetworkScoringTest.dll_, and _SC4LotNetworkScoringTest.ini_ into the top-level of the Plugins folder in the SimCity 4 installation directory or Documents/SimCity 4 directory.
3. Start SimCity 4.

## Troubleshooting

The plugin should write a SC4LotNetworkScoringTest.log_ file in the same folder as the plugin.    
The log contains status information for the most recent run of the plugin.

# License

This project is licensed under the terms of the GNU Lesser General Public License version 3.0.    
See [LICENSE.txt](LICENSE.txt) for more information.

## 3rd party code

[gzcom-dll](https://github.com/nsgomez/gzcom-dll) - LGPL 2.1 or later License.      
[Windows Implementation Library](https://github.com/microsoft/wil) - MIT License    
[SC4Fix](https://github.com/nsgomez/sc4fix) - MIT License.    
[Boost.PropertyTree](https://www.boost.org/doc/libs/1_84_0/doc/html/property_tree.html) - Boost Software License, Version 1.0.    

# Source Code

## Prerequisites

* Visual Studio 2022* 
* `git submodule update --init`
* [VCPkg](https://github.com/microsoft/vcpkg) with the Visual Studio integration


## Building the plugin

* Open the solution in the `src` folder
* Update the post build events to copy the build output to you SimCity 4 application plugins folder.
* Build the solution

## Debugging the plugin

Visual Studio can be configured to launch SimCity 4 on the Debugging page of the project properties.
I configured the debugger to launch the game in a window with the following command line:    
`-intro:off -CPUcount:1 -w -CustomResolution:enabled -r1920x1080x32`

You may need to adjust the resolution for your screen.
