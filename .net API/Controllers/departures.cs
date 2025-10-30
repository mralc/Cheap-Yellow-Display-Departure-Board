using Microsoft.AspNetCore.Mvc;
using System.Timers;

[ApiController]
[Route("api/[controller]")]
public class DeparturesController : ControllerBase
{
    private static string _status1 = "Delayed"; // Shared state for flipping status (line 44)
    private static string _status2 = "Canceled"; // Shared state for flipping status (line 45)
    private static readonly System.Timers.Timer _timer;
    private static readonly object _lock = new(); // Lock object for thread safety

    static DeparturesController()
    {
        // Initialize the timer to flip the statuses every 30 seconds
        _timer = new System.Timers.Timer(30000); // 30 seconds
        _timer.Elapsed += (sender, e) => FlipStatuses();
        _timer.Start();
    }

    private static void FlipStatuses()
    {
        lock (_lock) // Ensure thread safety when updating statuses
        {
            _status1 = _status1 == "Delayed" ? "On Time" : "Delayed";
            _status2 = _status2 == "Canceled" ? "Delayed" : "Cancelled";
        }
    }

    [HttpGet]
    public IActionResult GetDepartures()
    {
        // Get the current time
        var currentTime = DateTime.Now;

        string currentStatus1, currentStatus2;
        lock (_lock) // Ensure thread-safe access to statuses
        {
            currentStatus1 = _status1;
            currentStatus2 = _status2;
        }

        var departures = new[]
        {
            new { Platform = "1", Destination = "Dereham", TimeDeparting = currentTime.AddMinutes(5).ToString("HH:mm"), Status = "On Time" },
            new { Platform = "2", Destination = "Norwich", TimeDeparting = currentTime.AddMinutes(10).ToString("HH:mm"), Status = "On Time" },
            new { Platform = "3", Destination = "Oscarville", TimeDeparting = currentTime.AddMinutes(15).ToString("HH:mm"), Status = currentStatus1 }, // Dynamic status (line 44)
            new { Platform = "4", Destination = "Cambridge", TimeDeparting = currentTime.AddMinutes(20).ToString("HH:mm"), Status = currentStatus2 }, // Dynamic status (line 45)
        };

        var response = new
        {
            CurrentTime = currentTime.ToString("HH:mm"),
            Departures = departures
        };

        return Ok(response);
    }
}