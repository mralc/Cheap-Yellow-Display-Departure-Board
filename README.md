# Cheap Yellow Display (CYD) Departure Board

![Demo of Departure Board](./departuresboard.gif)

A project created for the review of CYD on [TuxJam EP 125](https://tuxjam.otherside.network/). The challenge was to review and use a cheap yellow display.

My goal is to display text on a screen, similar to a departure board at a train station. Initially, I considered connecting it to the National Rail API, but it uses SOAP requests. My son has a model railway, and I'd like to connect the display to that as well.

This repository contains a local .NET 8 API that generates dummy data. There is also ESP32 Arduino code that polls the .NET API and displays the data on the screen. To install the required libraries for the display, please follow the guide at [Random Nerd Tutorials: Cheap Yellow Display ESP32 2.4" 320x240](https://randomnerdtutorials.com/cheap-yellow-display-esp32-2432s028r/).

