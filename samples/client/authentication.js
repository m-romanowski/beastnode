var username = "user"
var password = "password"
        
$.ajax
({
    type: "GET",
    url: "http://127.0.0.1:9000/auth/basic",
    dataType: 'json',
    headers: {
        "Authorization": "Basic " + btoa(username + ":" + password)
    },
    success: function (response){
        alert('Authenticated as ' + response.user);
    },
    error: function (xhr){
        alert('Authentication failed: ' + xhr.status);
    }
});
